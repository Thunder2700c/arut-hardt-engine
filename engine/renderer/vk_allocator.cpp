// SPDX-License-Identifier: MPL-2.0
#define VMA_IMPLEMENTATION
#include "renderer/vk_allocator.hpp"
#include "platform/logger.hpp"

#include <cstring>

namespace owe::render {

bool VkAllocator::init(
    VkInstance instance,
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    uint32_t apiVersion
) {
    VmaVulkanFunctions funcs{};
    funcs.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
    funcs.vkGetDeviceProcAddr = vkGetDeviceProcAddr;

    VmaAllocatorCreateInfo info{};
    info.vulkanApiVersion = apiVersion;
    info.physicalDevice = physicalDevice;
    info.device = device;
    info.instance = instance;
    info.pVulkanFunctions = &funcs;

    const VkResult res = vmaCreateAllocator(&info, &mAllocator);
    if (res != VK_SUCCESS) {
        LOGE("vmaCreateAllocator failed: %d", static_cast<int>(res));
        return false;
    }
    LOGI("VMA allocator initialized (Vulkan API %u.%u)",
         VK_API_VERSION_MAJOR(apiVersion), VK_API_VERSION_MINOR(apiVersion));
    return true;
}

void VkAllocator::shutdown() {
    if (mAllocator != VK_NULL_HANDLE) {
        vmaDestroyAllocator(mAllocator);
        mAllocator = VK_NULL_HANDLE;
    }
}

bool VkAllocator::createHostVisibleBuffer(
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    const void* initialData,
    GpuBuffer& outBuffer
) {
    outBuffer = {};
    if (size == 0 || mAllocator == VK_NULL_HANDLE) {
        return false;
    }

    VkBufferCreateInfo bufInfo{};
    bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufInfo.size = size;
    bufInfo.usage = usage;
    bufInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
    allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                      VMA_ALLOCATION_CREATE_MAPPED_BIT;

    VmaAllocationInfo resultInfo{};
    const VkResult res = vmaCreateBuffer(
        mAllocator, &bufInfo, &allocInfo, &outBuffer.buffer, &outBuffer.allocation, &resultInfo
    );
    if (res != VK_SUCCESS) {
        LOGE("vmaCreateBuffer failed (%d) size=%llu",
             static_cast<int>(res), static_cast<unsigned long long>(size));
        return false;
    }
    outBuffer.size = size;

    if (initialData && resultInfo.pMappedData) {
        std::memcpy(resultInfo.pMappedData, initialData, static_cast<size_t>(size));
        vmaFlushAllocation(mAllocator, outBuffer.allocation, 0, size);
    }
    return true;
}

void VkAllocator::destroyBuffer(GpuBuffer& buf) {
    if (mAllocator != VK_NULL_HANDLE && buf.buffer != VK_NULL_HANDLE) {
        vmaDestroyBuffer(mAllocator, buf.buffer, buf.allocation);
    }
    buf = {};
}

}  // namespace owe::render
