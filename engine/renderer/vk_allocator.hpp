// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>

#include <cstddef>

namespace owe::render {

struct GpuBuffer {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
};

class VkAllocator {
public:
    bool init(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, uint32_t apiVersion);
    void shutdown();

    VmaAllocator handle() const { return mAllocator; }

    bool createHostVisibleBuffer(
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        const void* initialData,
        GpuBuffer& outBuffer
    );
    void destroyBuffer(GpuBuffer& buf);

private:
    VmaAllocator mAllocator = VK_NULL_HANDLE;
};

}  // namespace owe::render
