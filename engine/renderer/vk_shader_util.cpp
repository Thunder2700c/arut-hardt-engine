// SPDX-License-Identifier: MPL-2.0
#include "renderer/vk_shader_util.hpp"
#include "platform/logger.hpp"

#include <vector>

namespace owe::render {

VkShaderModule loadShaderModule(VkDevice device, AAssetManager* assets, const char* assetPath) {
    if (!device || !assets || !assetPath) {
        return VK_NULL_HANDLE;
    }
    AAsset* file = AAssetManager_open(assets, assetPath, AASSET_MODE_BUFFER);
    if (!file) {
        LOGE("Shader asset missing: %s", assetPath);
        return VK_NULL_HANDLE;
    }
    const off_t size = AAsset_getLength(file);
    if (size <= 0 || (size % 4) != 0) {
        AAsset_close(file);
        LOGE("Invalid SPIR-V size (%ld) for %s", static_cast<long>(size), assetPath);
        return VK_NULL_HANDLE;
    }
    std::vector<uint32_t> code(static_cast<size_t>(size) / 4);
    const int read = AAsset_read(file, code.data(), static_cast<size_t>(size));
    AAsset_close(file);
    if (read != size) {
        LOGE("Incomplete shader read for %s", assetPath);
        return VK_NULL_HANDLE;
    }

    VkShaderModuleCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = static_cast<size_t>(size);
    ci.pCode = code.data();

    VkShaderModule mod = VK_NULL_HANDLE;
    if (vkCreateShaderModule(device, &ci, nullptr, &mod) != VK_SUCCESS) {
        LOGE("vkCreateShaderModule failed for %s", assetPath);
        return VK_NULL_HANDLE;
    }
    return mod;
}

}  // namespace owe::render
