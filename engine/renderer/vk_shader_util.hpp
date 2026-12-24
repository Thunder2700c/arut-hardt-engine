// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <android/asset_manager.h>
#include <vulkan/vulkan.h>

namespace owe::render {

VkShaderModule loadShaderModule(VkDevice device, AAssetManager* assets, const char* assetPath);

}  // namespace owe::render
