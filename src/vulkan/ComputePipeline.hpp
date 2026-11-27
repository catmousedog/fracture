#pragma once

#include "backend/Backend.hpp"
#include "flavours/PushConstants.hpp"
#include "slang/SlangContext.hpp"
#include "vulkan/VulkanImage.hpp"

class ComputePipeline
{
    /* ======================== SETUP ======================= */
  public:
    ComputePipeline(SlangContext& slang, VulkanCore& vulkanCore, VulkanImage& vulkanImage, Flavours& flavours);

  private:
    void createDescriptorPool();

    void createDescriptorLayout();

    void createDescriptorSet();

    /* ================== PUBLIC FUNCTIONS ================== */
  public:
    void createUniformBuffer(const Flavours& flavours);

    void createPipeline();

    void updateImageDescriptor();

    void updateUBODescriptor(const Flavours& flavours);

    void updateUniformBuffer(const Flavours& flavours);

    void bind(VulkanQueue& computeQueue);

    void readShader(Flavours& flavours);

    void pushConstants(VulkanQueue& computeQueue, const PushConstants& push);

    /* ====================== VARIABLES ===================== */
  private:
    SlangContext& _slang;
    VulkanCore&   _vulkanCore;
    VulkanImage&  _vulkanImage;

    vk::raii::PipelineLayout _pipelineLayout = nullptr;
    vk::raii::Pipeline       _pipeline       = nullptr;

    vk::raii::DescriptorPool      _descriptorPool      = nullptr;
    vk::raii::DescriptorSetLayout _descriptorSetLayout = nullptr;
    vk::raii::DescriptorSet       _descriptorSet       = nullptr;

    // UBO
    vk::raii::Buffer       _buffer = nullptr;
    vk::raii::DeviceMemory _memory = nullptr;
    void*                  _mapped = nullptr;

    vk::raii::ShaderModule _shader = nullptr;
};