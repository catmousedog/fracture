#pragma once

#include "backend/Backend.hpp"
#include "slang/SlangContext.hpp"
#include "vulkan/ComputePipeline.hpp"

#include <glm/glm.hpp>

class GPUBackend : public Backend
{
    /* ======================== SETUP ======================= */
  public:
    GPUBackend(
        SlangContext& slang, VulkanCore& vulkanCore, VulkanImage& vulkanImage, VulkanQueue& vulkanQueue, State& settings
    );

    virtual ~GPUBackend() = default;

    /* ================== HELPER FUNCTIONS ================== */
  private:
    virtual void onResize() override;

    virtual void onFlavourChange() override;

    virtual void onFlavourUpdate() override;

    virtual void recompute() override;

    /* ====================== VARIABLES ===================== */

    VulkanCore&     _vulkanCore;
    VulkanImage&    _vulkanImage;
    VulkanQueue&    _vulkanQueue;
    ComputePipeline _computePipeline;

    vk::raii::QueryPool _queryPool = nullptr;
    float               _timestampPeriod; // ns per timestamp period
    uint64_t            _timestampMask;
    vector<bool>        _timestampReady;
};