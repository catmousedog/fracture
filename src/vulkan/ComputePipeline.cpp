#include "ComputePipeline.hpp"

////////////////////////////////////////////////////////////

namespace
{

constexpr size_t UBO_MINSIZE = 1;

}

////////////////////////////////////////////////////////////

ComputePipeline::ComputePipeline(
    SlangContext& slang, VulkanCore& vulkanCore, VulkanImage& vulkanImage, Flavours& flavours
)
    : _slang(slang),
      _vulkanCore(vulkanCore),
      _vulkanImage(vulkanImage)
{
    createDescriptorPool();
    createDescriptorLayout();
    createDescriptorSet();
    readShader(flavours); // slang reflection UBO size
    createUniformBuffer(flavours);
    updateImageDescriptor();
    updateUBODescriptor(flavours);
    createPipeline();
}

////////////////////////////////////////////////////////////

void ComputePipeline::createDescriptorPool()
{
    // --- Pool Sizes --- //
    std::array<vk::DescriptorPoolSize, 2> poolSizes = {{
        {.type = vk::DescriptorType::eStorageImage, .descriptorCount = 1},
        {.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = 1},
    }};

    // --- Create Descriptor Pool --- //
    vk::DescriptorPoolCreateInfo poolInfo{
        .flags         = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
        .maxSets       = 1,
        .poolSizeCount = 2,
        .pPoolSizes    = poolSizes.data()
    };
    _descriptorPool = _vulkanCore.getDevice().createDescriptorPool(poolInfo);
}

////////////////////////////////////////////////////////////

void ComputePipeline::createDescriptorLayout()
{
    // --- Bindings --- //
    std::array<vk::DescriptorSetLayoutBinding, 2> bindings = {
        {{.binding         = 0,
          .descriptorType  = vk::DescriptorType::eStorageImage,
          .descriptorCount = 1,
          .stageFlags      = vk::ShaderStageFlagBits::eCompute},
         {.binding         = 1,
          .descriptorType  = vk::DescriptorType::eUniformBuffer,
          .descriptorCount = 1,
          .stageFlags      = vk::ShaderStageFlagBits::eCompute}}
    };

    // --- Create Descriptor Set Layout --- //
    vk::DescriptorSetLayoutCreateInfo layoutInfo{
        .bindingCount = bindings.size(), //
        .pBindings    = bindings.data()  //
    };
    _descriptorSetLayout = _vulkanCore.getDevice().createDescriptorSetLayout(layoutInfo);
}

////////////////////////////////////////////////////////////

void ComputePipeline::createDescriptorSet()
{
    // --- Allocate Descriptor Set --- //
    vk::DescriptorSetAllocateInfo allocInfo{
        .descriptorPool     = _descriptorPool,       //
        .descriptorSetCount = 1,                     //
        .pSetLayouts        = &*_descriptorSetLayout //
    };
    _descriptorSet = std::move(_vulkanCore.getDevice().allocateDescriptorSets(allocInfo).front());
}

////////////////////////////////////////////////////////////

void ComputePipeline::createUniformBuffer(const Flavours& flavours)
{
    size_t uboSize = std::max(flavours.size, UBO_MINSIZE);

    std::tie(_buffer, _memory) = _vulkanCore.createBuffer(
        uboSize,
        vk::BufferUsageFlagBits::eUniformBuffer,
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
    );

    _mapped = _memory.mapMemory(0, uboSize);
}

////////////////////////////////////////////////////////////

void ComputePipeline::createPipeline()
{
    vk::PipelineShaderStageCreateInfo compShaderStageInfo{
        .stage = vk::ShaderStageFlagBits::eCompute, .module = _shader, .pName = "compMain"
    };

    // --- Push Constants --- //
    vk::PushConstantRange pushConstantRange{
        .stageFlags = vk::ShaderStageFlagBits::eCompute, .offset = 0, .size = sizeof(PushConstants)
    };

    /* =================== CREATE PIPELINE ================== */
    vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
        .setLayoutCount         = 1,
        .pSetLayouts            = &*_descriptorSetLayout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges    = &pushConstantRange
    };
    _pipelineLayout = _vulkanCore.getDevice().createPipelineLayout(pipelineLayoutInfo);

    vk::ComputePipelineCreateInfo pipelineInfo{
        .stage  = compShaderStageInfo, //
        .layout = _pipelineLayout      //
    };

    _pipeline = vk::raii::Pipeline(_vulkanCore.getDevice(), nullptr, pipelineInfo);
}

////////////////////////////////////////////////////////////

void ComputePipeline::updateImageDescriptor()
{
    vk::DescriptorImageInfo imageInfo{
        .imageView = _vulkanImage.getComputeImageView(), .imageLayout = vk::ImageLayout::eGeneral
    };

    vk::WriteDescriptorSet write{
        .dstSet          = _descriptorSet,
        .dstBinding      = 0,
        .descriptorCount = 1,
        .descriptorType  = vk::DescriptorType::eStorageImage,
        .pImageInfo      = &imageInfo
    };
    _vulkanCore.getDevice().updateDescriptorSets(write, {});
}

////////////////////////////////////////////////////////////

void ComputePipeline::updateUBODescriptor(const Flavours& flavours)
{
    size_t uboSize = std::max(flavours.size, UBO_MINSIZE);

    vk::DescriptorBufferInfo bufferInfo{.buffer = _buffer, .offset = 0, .range = uboSize};

    vk::WriteDescriptorSet write{
        .dstSet          = _descriptorSet,
        .dstBinding      = 1,
        .descriptorCount = 1,
        .descriptorType  = vk::DescriptorType::eUniformBuffer,
        .pBufferInfo     = &bufferInfo
    };
    _vulkanCore.getDevice().updateDescriptorSets(write, {});
}

////////////////////////////////////////////////////////////

void ComputePipeline::updateUniformBuffer(const Flavours& flavours)
{
    size_t size = flavours.size;
    if (size)
        flavours.write(std::span<std::byte>(static_cast<std::byte*>(_mapped), size));
}

////////////////////////////////////////////////////////////

void ComputePipeline::bind(VulkanQueue& computeQueue)
{
    auto& commandBuffer = computeQueue.getCommandBuffer();

    // --- Bind Descriptor Set --- //
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute, *_pipeline);
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, _pipelineLayout, 0, *_descriptorSet, nullptr);
}

////////////////////////////////////////////////////////////

void ComputePipeline::readShader(Flavours& flavours)
{
    vector<uint32_t> spirv = _slang.compileComputeShader(flavours);

    _shader = _vulkanCore.createShaderModule(spirv);
}

////////////////////////////////////////////////////////////

void ComputePipeline::pushConstants(VulkanQueue& computeQueue, const PushConstants& push)
{
    auto& commandBuffer = computeQueue.getCommandBuffer();
    commandBuffer.pushConstants(_pipelineLayout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(PushConstants), &push);
}

////////////////////////////////////////////////////////////