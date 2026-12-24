// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <android/native_window.h>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>

namespace owe::render {

class VkContext {
public:
    bool init(ANativeWindow* window, bool enableValidation);
    bool recreateSurface(ANativeWindow* window);
    void destroySurface();
    void shutdown();

    VkInstance instance() const { return mInstance; }
    VkSurfaceKHR surface() const { return mSurface; }
    VkPhysicalDevice physicalDevice() const { return mPhysicalDevice; }
    VkDevice device() const { return mDevice; }
    VkQueue graphicsQueue() const { return mGraphicsQueue; }
    VkQueue presentQueue() const { return mPresentQueue; }
    uint32_t graphicsFamily() const { return mGraphicsFamily; }
    uint32_t presentFamily() const { return mPresentFamily; }
    uint32_t apiVersion() const { return mApiVersion; }
    const std::string& gpuName() const { return mGpuName; }
    const std::string& vulkanVersionString() const { return mVulkanVersionStr; }

private:
    bool createInstance(bool enableValidation);
    bool pickPhysicalDevice();
    bool createLogicalDevice();
    bool createSurfaceForWindow(ANativeWindow* window);

    VkInstance mInstance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT mDebugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR mSurface = VK_NULL_HANDLE;
    VkPhysicalDevice mPhysicalDevice = VK_NULL_HANDLE;
    VkDevice mDevice = VK_NULL_HANDLE;
    VkQueue mGraphicsQueue = VK_NULL_HANDLE;
    VkQueue mPresentQueue = VK_NULL_HANDLE;
    uint32_t mGraphicsFamily = UINT32_MAX;
    uint32_t mPresentFamily = UINT32_MAX;
    uint32_t mApiVersion = VK_API_VERSION_1_1;
    std::string mGpuName = "Unknown";
    std::string mVulkanVersionStr = "1.1";
};

}  // namespace owe::render
