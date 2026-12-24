// SPDX-License-Identifier: MPL-2.0
#include "renderer/vk_context.hpp"
#include "platform/logger.hpp"

#include <cstdio>
#include <cstring>
#include <set>
#include <vector>

namespace owe::render {
namespace {

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT /*type*/,
    const VkDebugUtilsMessengerCallbackDataEXT* data,
    void* /*userData*/
) {
    if (!data || !data->pMessage) {
        return VK_FALSE;
    }
    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        LOGE("[VK] %s", data->pMessage);
    } else if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        LOGW("[VK] %s", data->pMessage);
    }
    return VK_FALSE;
}

bool hasExtension(const std::vector<VkExtensionProperties>& exts, const char* name) {
    for (const auto& e : exts) {
        if (std::strcmp(e.extensionName, name) == 0) {
            return true;
        }
    }
    return false;
}

bool hasLayer(const std::vector<VkLayerProperties>& layers, const char* name) {
    for (const auto& l : layers) {
        if (std::strcmp(l.layerName, name) == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace

bool VkContext::init(ANativeWindow* window, bool enableValidation) {
    if (!window) {
        LOGE("VkContext::init called with null ANativeWindow");
        return false;
    }
    if (!createInstance(enableValidation)) {
        return false;
    }
    if (!createSurfaceForWindow(window)) {
        return false;
    }
    if (!pickPhysicalDevice()) {
        return false;
    }
    if (!createLogicalDevice()) {
        return false;
    }
    return true;
}

bool VkContext::createInstance(bool enableValidation) {
    uint32_t extCount = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &extCount, nullptr);
    std::vector<VkExtensionProperties> availableExts(extCount);
    vkEnumerateInstanceExtensionProperties(nullptr, &extCount, availableExts.data());

    std::vector<const char*> exts = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
    };

    const bool hasDebugUtils = enableValidation &&
                               hasExtension(availableExts, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    if (hasDebugUtils) {
        exts.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    uint32_t layerCount = 0;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    std::vector<const char*> layers;
    constexpr const char* kValidationLayer = "VK_LAYER_KHRONOS_validation";
    if (enableValidation && hasLayer(availableLayers, kValidationLayer)) {
        layers.push_back(kValidationLayer);
    }

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "OpenWorldEngine";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.pEngineName = "arut-hardt-engine";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = VK_API_VERSION_1_1;

    VkInstanceCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.pApplicationInfo = &appInfo;
    ci.enabledExtensionCount = static_cast<uint32_t>(exts.size());
    ci.ppEnabledExtensionNames = exts.data();
    ci.enabledLayerCount = static_cast<uint32_t>(layers.size());
    ci.ppEnabledLayerNames = layers.data();

    const VkResult res = vkCreateInstance(&ci, nullptr, &mInstance);
    if (res != VK_SUCCESS) {
        LOGE("vkCreateInstance failed: %d", static_cast<int>(res));
        return false;
    }

    if (hasDebugUtils) {
        auto createFn = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(mInstance, "vkCreateDebugUtilsMessengerEXT")
        );
        if (createFn) {
            VkDebugUtilsMessengerCreateInfoEXT msgCi{};
            msgCi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
            msgCi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                    VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            msgCi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
            msgCi.pfnUserCallback = debugCallback;
            if (createFn(mInstance, &msgCi, nullptr, &mDebugMessenger) != VK_SUCCESS) {
                mDebugMessenger = VK_NULL_HANDLE;
            }
        }
    }
    LOGI("VkInstance created (layers=%zu, debugUtils=%d)", layers.size(), hasDebugUtils ? 1 : 0);
    return true;
}

bool VkContext::createSurfaceForWindow(ANativeWindow* window) {
    auto createSurfaceFn = reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
        vkGetInstanceProcAddr(mInstance, "vkCreateAndroidSurfaceKHR")
    );
    if (!createSurfaceFn) {
        LOGE("vkCreateAndroidSurfaceKHR entry point missing");
        return false;
    }
    VkAndroidSurfaceCreateInfoKHR ci{};
    ci.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
    ci.window = window;

    const VkResult res = createSurfaceFn(mInstance, &ci, nullptr, &mSurface);
    if (res != VK_SUCCESS) {
        LOGE("vkCreateAndroidSurfaceKHR failed: %d", static_cast<int>(res));
        return false;
    }
    return true;
}

bool VkContext::recreateSurface(ANativeWindow* window) {
    destroySurface();
    return createSurfaceForWindow(window);
}

void VkContext::destroySurface() {
    if (mInstance != VK_NULL_HANDLE && mSurface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(mInstance, mSurface, nullptr);
        mSurface = VK_NULL_HANDLE;
    }
}

bool VkContext::pickPhysicalDevice() {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(mInstance, &count, nullptr);
    if (count == 0) {
        LOGE("No Vulkan physical devices available");
        return false;
    }
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(mInstance, &count, devices.data());

    for (VkPhysicalDevice dev : devices) {
        uint32_t qCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(dev, &qCount, nullptr);
        std::vector<VkQueueFamilyProperties> queues(qCount);
        vkGetPhysicalDeviceQueueFamilyProperties(dev, &qCount, queues.data());

        uint32_t gfx = UINT32_MAX;
        uint32_t pres = UINT32_MAX;
        for (uint32_t i = 0; i < qCount; ++i) {
            if ((queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0 && gfx == UINT32_MAX) {
                gfx = i;
            }
            VkBool32 supported = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(dev, i, mSurface, &supported);
            if (supported == VK_TRUE && pres == UINT32_MAX) {
                pres = i;
            }
        }
        if (gfx == UINT32_MAX || pres == UINT32_MAX) {
            continue;
        }

        uint32_t extCount = 0;
        vkEnumerateDeviceExtensionProperties(dev, nullptr, &extCount, nullptr);
        std::vector<VkExtensionProperties> devExts(extCount);
        vkEnumerateDeviceExtensionProperties(dev, nullptr, &extCount, devExts.data());
        if (!hasExtension(devExts, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
            continue;
        }

        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(dev, &props);
        if (props.apiVersion < VK_API_VERSION_1_1) {
            continue;
        }

        mPhysicalDevice = dev;
        mGraphicsFamily = gfx;
        mPresentFamily = pres;
        mApiVersion = VK_API_VERSION_1_1;
        mGpuName = props.deviceName;
        char verBuf[48];
        std::snprintf(
            verBuf, sizeof(verBuf), "%u.%u.%u",
            VK_API_VERSION_MAJOR(props.apiVersion),
            VK_API_VERSION_MINOR(props.apiVersion),
            VK_API_VERSION_PATCH(props.apiVersion)
        );
        mVulkanVersionStr = verBuf;
        LOGI("GPU selected: %s (Vulkan %s, gfx=%u, present=%u)",
             mGpuName.c_str(), mVulkanVersionStr.c_str(), mGraphicsFamily, mPresentFamily);
        return true;
    }

    LOGE("No suitable Vulkan 1.1 device with swapchain support found");
    return false;
}

bool VkContext::createLogicalDevice() {
    std::set<uint32_t> uniqueFamilies = {mGraphicsFamily, mPresentFamily};
    std::vector<VkDeviceQueueCreateInfo> queueInfos;
    const float priority = 1.0f;
    for (uint32_t fam : uniqueFamilies) {
        VkDeviceQueueCreateInfo qci{};
        qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qci.queueFamilyIndex = fam;
        qci.queueCount = 1;
        qci.pQueuePriorities = &priority;
        queueInfos.push_back(qci);
    }

    const char* deviceExts[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkPhysicalDeviceFeatures features{};

    VkDeviceCreateInfo dci{};
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
    dci.pQueueCreateInfos = queueInfos.data();
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = deviceExts;
    dci.pEnabledFeatures = &features;

    const VkResult res = vkCreateDevice(mPhysicalDevice, &dci, nullptr, &mDevice);
    if (res != VK_SUCCESS) {
        LOGE("vkCreateDevice failed: %d", static_cast<int>(res));
        return false;
    }
    vkGetDeviceQueue(mDevice, mGraphicsFamily, 0, &mGraphicsQueue);
    vkGetDeviceQueue(mDevice, mPresentFamily, 0, &mPresentQueue);
    return true;
}

void VkContext::shutdown() {
    if (mDevice != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(mDevice);
        vkDestroyDevice(mDevice, nullptr);
        mDevice = VK_NULL_HANDLE;
    }
    destroySurface();
    if (mInstance != VK_NULL_HANDLE) {
        if (mDebugMessenger != VK_NULL_HANDLE) {
            auto destroyFn = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
                vkGetInstanceProcAddr(mInstance, "vkDestroyDebugUtilsMessengerEXT")
            );
            if (destroyFn) {
                destroyFn(mInstance, mDebugMessenger, nullptr);
            }
            mDebugMessenger = VK_NULL_HANDLE;
        }
        vkDestroyInstance(mInstance, nullptr);
        mInstance = VK_NULL_HANDLE;
    }
    mPhysicalDevice = VK_NULL_HANDLE;
}

}  // namespace owe::render
