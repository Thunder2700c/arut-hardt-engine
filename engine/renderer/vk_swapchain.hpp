// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "renderer/vk_allocator.hpp"
#include "renderer/vk_context.hpp"

#include <cstdint>
#include <vector>

namespace owe::render {

class VkSwapchain {
public:
    bool create(VkContext& ctx, VkAllocator& alloc, uint32_t fallbackW, uint32_t fallbackH);
    void destroy(VkDevice device, VkAllocator& alloc);

    VkSwapchainKHR handle() const { return mSwapchain; }
    VkRenderPass renderPass() const { return mRenderPass; }
    VkExtent2D extent() const { return mSwapchainExtent; }
    VkExtent2D logicalExtent() const { return mLogicalExtent; }
    float logicalAspect() const { return mLogicalAspect; }
    VkSurfaceTransformFlagBitsKHR preTransform() const { return mPreTransform; }
    bool needsManualSrgbEncode() const { return mManualSrgbEncode; }
    VkFramebuffer framebuffer(size_t index) const { return mFramebuffers[index]; }
    size_t imageCount() const { return mImages.size(); }

private:
    bool createRenderPass(VkDevice device);
    bool createDepthResources(VkContext& ctx, VkAllocator& alloc);
    bool createFramebuffers(VkDevice device);

    VkSwapchainKHR mSwapchain = VK_NULL_HANDLE;
    VkFormat mColorFormat = VK_FORMAT_R8G8B8A8_SRGB;
    VkFormat mDepthFormat = VK_FORMAT_D32_SFLOAT;
    bool mManualSrgbEncode = false;

    VkExtent2D mSwapchainExtent{1280, 720};
    VkExtent2D mLogicalExtent{1280, 720};
    float mLogicalAspect = 16.0f / 9.0f;
    VkSurfaceTransformFlagBitsKHR mPreTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;

    std::vector<VkImage> mImages;
    std::vector<VkImageView> mImageViews;
    VkImage mDepthImage = VK_NULL_HANDLE;
    VmaAllocation mDepthAlloc = VK_NULL_HANDLE;
    VkImageView mDepthView = VK_NULL_HANDLE;
    VkRenderPass mRenderPass = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> mFramebuffers;
};

}  // namespace owe::render
