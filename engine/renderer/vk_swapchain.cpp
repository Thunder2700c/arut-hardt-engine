// SPDX-License-Identifier: MPL-2.0
#include "renderer/vk_swapchain.hpp"
#include "platform/logger.hpp"

#include <algorithm>
#include <array>

namespace owe::render {
namespace {

bool isSrgbFormat(VkFormat fmt) {
    return fmt == VK_FORMAT_R8G8B8A8_SRGB || fmt == VK_FORMAT_B8G8R8A8_SRGB;
}

const char* transformName(VkSurfaceTransformFlagBitsKHR t) {
    switch (t) {
        case VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR: return "IDENTITY";
        case VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR: return "ROTATE_90";
        case VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR: return "ROTATE_180";
        case VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR: return "ROTATE_270";
        default: return "OTHER";
    }
}

VkSurfaceFormatKHR pickSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
    for (const auto& f : formats) {
        if ((f.format == VK_FORMAT_R8G8B8A8_SRGB || f.format == VK_FORMAT_B8G8R8A8_SRGB) &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return f;
        }
    }
    for (const auto& f : formats) {
        if (f.format == VK_FORMAT_R8G8B8A8_UNORM || f.format == VK_FORMAT_B8G8R8A8_UNORM) {
            return f;
        }
    }
    return formats[0];
}

VkCompositeAlphaFlagBitsKHR pickCompositeAlpha(VkCompositeAlphaFlagsKHR supported) {
    const VkCompositeAlphaFlagBitsKHR candidates[] = {
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
        VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
    };
    for (auto c : candidates) {
        if ((supported & c) != 0) {
            return c;
        }
    }
    return VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
}

VkFormat pickDepthFormat(VkPhysicalDevice physDevice) {
    const VkFormat candidates[] = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D24_UNORM_S8_UINT,
        VK_FORMAT_D16_UNORM,
    };
    for (VkFormat fmt : candidates) {
        VkFormatProperties props{};
        vkGetPhysicalDeviceFormatProperties(physDevice, fmt, &props);
        if ((props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0) {
            return fmt;
        }
    }
    return VK_FORMAT_D16_UNORM;
}

}  // namespace

bool VkSwapchain::create(VkContext& ctx, VkAllocator& alloc, uint32_t fallbackW, uint32_t fallbackH) {
    VkSurfaceCapabilitiesKHR caps{};
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ctx.physicalDevice(), ctx.surface(), &caps) != VK_SUCCESS) {
        LOGE("vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed");
        return false;
    }

    uint32_t fmtCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physicalDevice(), ctx.surface(), &fmtCount, nullptr);
    if (fmtCount == 0) {
        LOGE("No surface formats available");
        return false;
    }
    std::vector<VkSurfaceFormatKHR> formats(fmtCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physicalDevice(), ctx.surface(), &fmtCount, formats.data());
    const VkSurfaceFormatKHR chosenFormat = pickSurfaceFormat(formats);
    mColorFormat = chosenFormat.format;
    mManualSrgbEncode = !isSrgbFormat(mColorFormat);

    // Match preTransform strictly to currentTransform to avoid SurfaceFlinger rotation pass.
    mPreTransform = caps.currentTransform;
    const bool rotated90or270 =
        (mPreTransform == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR) ||
        (mPreTransform == VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR);

    uint32_t surfW = caps.currentExtent.width;
    uint32_t surfH = caps.currentExtent.height;
    if (surfW == UINT32_MAX || surfH == UINT32_MAX || surfW == 0 || surfH == 0) {
        surfW = std::max(fallbackW, 1u);
        surfH = std::max(fallbackH, 1u);
    }

    // Per Android Vulkan pre-rotation guide: swap width/height to build displaySizeIdentity.
    mLogicalExtent = {surfW, surfH};
    if (rotated90or270) {
        mSwapchainExtent = {surfH, surfW};
        if (mLogicalExtent.width < mLogicalExtent.height) {
            std::swap(mLogicalExtent.width, mLogicalExtent.height);
        }
    } else {
        mSwapchainExtent = {surfW, surfH};
    }

    mSwapchainExtent.width = std::clamp(mSwapchainExtent.width, caps.minImageExtent.width, caps.maxImageExtent.width);
    mSwapchainExtent.height = std::clamp(mSwapchainExtent.height, caps.minImageExtent.height, caps.maxImageExtent.height);
    mLogicalAspect = static_cast<float>(mLogicalExtent.width) / std::max(1.0f, static_cast<float>(mLogicalExtent.height));

    uint32_t imageCount = std::max(caps.minImageCount + 1, 3u);
    if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) {
        imageCount = caps.maxImageCount;
    }

    VkSwapchainCreateInfoKHR sci{};
    sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sci.surface = ctx.surface();
    sci.minImageCount = imageCount;
    sci.imageFormat = mColorFormat;
    sci.imageColorSpace = chosenFormat.colorSpace;
    sci.imageExtent = mSwapchainExtent;
    sci.imageArrayLayers = 1;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sci.preTransform = mPreTransform;
    sci.compositeAlpha = pickCompositeAlpha(caps.supportedCompositeAlpha);
    sci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sci.clipped = VK_TRUE;

    uint32_t families[] = {ctx.graphicsFamily(), ctx.presentFamily()};
    if (ctx.graphicsFamily() != ctx.presentFamily()) {
        sci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        sci.queueFamilyIndexCount = 2;
        sci.pQueueFamilyIndices = families;
    } else {
        sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    const VkResult res = vkCreateSwapchainKHR(ctx.device(), &sci, nullptr, &mSwapchain);
    if (res != VK_SUCCESS) {
        LOGE("vkCreateSwapchainKHR failed: %d", static_cast<int>(res));
        return false;
    }

    uint32_t actualCount = 0;
    vkGetSwapchainImagesKHR(ctx.device(), mSwapchain, &actualCount, nullptr);
    mImages.resize(actualCount);
    vkGetSwapchainImagesKHR(ctx.device(), mSwapchain, &actualCount, mImages.data());

    mImageViews.resize(actualCount, VK_NULL_HANDLE);
    for (uint32_t i = 0; i < actualCount; ++i) {
        VkImageViewCreateInfo iv{};
        iv.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        iv.image = mImages[i];
        iv.viewType = VK_IMAGE_VIEW_TYPE_2D;
        iv.format = mColorFormat;
        iv.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        iv.subresourceRange.levelCount = 1;
        iv.subresourceRange.layerCount = 1;
        if (vkCreateImageView(ctx.device(), &iv, nullptr, &mImageViews[i]) != VK_SUCCESS) {
            LOGE("vkCreateImageView failed for swapchain image %u", i);
            return false;
        }
    }

    mDepthFormat = pickDepthFormat(ctx.physicalDevice());
    if (!createDepthResources(ctx, alloc) || !createRenderPass(ctx.device()) || !createFramebuffers(ctx.device())) {
        return false;
    }

    LOGI("SWAPCHAIN extent=%ux%u currentTransform=%s preTransform=%s aspect=%.4f fmt=%d srgbManual=%d images=%u",
         mSwapchainExtent.width, mSwapchainExtent.height,
         transformName(caps.currentTransform), transformName(mPreTransform),
         mLogicalAspect, static_cast<int>(mColorFormat), mManualSrgbEncode ? 1 : 0, actualCount);
    return true;
}

bool VkSwapchain::createDepthResources(VkContext& ctx, VkAllocator& alloc) {
    VkImageCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = mDepthFormat;
    ici.extent = {mSwapchainExtent.width, mSwapchainExtent.height, 1};
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    aci.preferredFlags = VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT;

    VkResult res = vmaCreateImage(alloc.handle(), &ici, &aci, &mDepthImage, &mDepthAlloc, nullptr);
    if (res != VK_SUCCESS) {
        // Fallback without transient/lazily-allocated hint if driver rejects it.
        ici.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        aci.preferredFlags = 0;
        res = vmaCreateImage(alloc.handle(), &ici, &aci, &mDepthImage, &mDepthAlloc, nullptr);
        if (res != VK_SUCCESS) {
            LOGE("Depth image allocation failed: %d", static_cast<int>(res));
            return false;
        }
    }

    VkImageViewCreateInfo vci{};
    vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vci.image = mDepthImage;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = mDepthFormat;
    vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    vci.subresourceRange.levelCount = 1;
    vci.subresourceRange.layerCount = 1;
    return vkCreateImageView(ctx.device(), &vci, nullptr, &mDepthView) == VK_SUCCESS;
}

bool VkSwapchain::createRenderPass(VkDevice device) {
    VkAttachmentDescription colorAtt{};
    colorAtt.format = mColorFormat;
    colorAtt.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAtt.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAtt.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAtt.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAtt.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAtt.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentDescription depthAtt{};
    depthAtt.format = mDepthFormat;
    depthAtt.samples = VK_SAMPLE_COUNT_1_BIT;
    depthAtt.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAtt.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAtt.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAtt.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depthAtt.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depthRef{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = &depthRef;

    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0;
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    std::array<VkAttachmentDescription, 2> atts = {colorAtt, depthAtt};
    VkRenderPassCreateInfo rpci{};
    rpci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpci.attachmentCount = static_cast<uint32_t>(atts.size());
    rpci.pAttachments = atts.data();
    rpci.subpassCount = 1;
    rpci.pSubpasses = &subpass;
    rpci.dependencyCount = 1;
    rpci.pDependencies = &dep;
    return vkCreateRenderPass(device, &rpci, nullptr, &mRenderPass) == VK_SUCCESS;
}

bool VkSwapchain::createFramebuffers(VkDevice device) {
    mFramebuffers.resize(mImageViews.size(), VK_NULL_HANDLE);
    for (size_t i = 0; i < mImageViews.size(); ++i) {
        std::array<VkImageView, 2> atts = {mImageViews[i], mDepthView};
        VkFramebufferCreateInfo fbci{};
        fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fbci.renderPass = mRenderPass;
        fbci.attachmentCount = static_cast<uint32_t>(atts.size());
        fbci.pAttachments = atts.data();
        fbci.width = mSwapchainExtent.width;
        fbci.height = mSwapchainExtent.height;
        fbci.layers = 1;
        if (vkCreateFramebuffer(device, &fbci, nullptr, &mFramebuffers[i]) != VK_SUCCESS) {
            LOGE("vkCreateFramebuffer failed at index %zu", i);
            return false;
        }
    }
    return true;
}

void VkSwapchain::destroy(VkDevice device, VkAllocator& alloc) {
    for (VkFramebuffer fb : mFramebuffers) {
        if (fb != VK_NULL_HANDLE) vkDestroyFramebuffer(device, fb, nullptr);
    }
    mFramebuffers.clear();
    if (mRenderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device, mRenderPass, nullptr);
        mRenderPass = VK_NULL_HANDLE;
    }
    if (mDepthView != VK_NULL_HANDLE) {
        vkDestroyImageView(device, mDepthView, nullptr);
        mDepthView = VK_NULL_HANDLE;
    }
    if (mDepthImage != VK_NULL_HANDLE && alloc.handle() != VK_NULL_HANDLE) {
        vmaDestroyImage(alloc.handle(), mDepthImage, mDepthAlloc);
        mDepthImage = VK_NULL_HANDLE;
        mDepthAlloc = VK_NULL_HANDLE;
    }
    for (VkImageView iv : mImageViews) {
        if (iv != VK_NULL_HANDLE) vkDestroyImageView(device, iv, nullptr);
    }
    mImageViews.clear();
    mImages.clear();
    if (mSwapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(device, mSwapchain, nullptr);
        mSwapchain = VK_NULL_HANDLE;
    }
}

}  // namespace owe::render
