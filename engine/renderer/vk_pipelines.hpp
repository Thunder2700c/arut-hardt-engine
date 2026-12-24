// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "core/math_types.hpp"

#include <android/asset_manager.h>
#include <vulkan/vulkan.h>

namespace owe::render {

struct ScenePushConstants {
    Mat4 matrix;
    Vec4 camPosSrgb;
    Vec4 sunDirIntensity;
};

struct BlockVertex {
    Vec3 pos;
    Vec3 normal;
    Vec3 color;
};

struct HudVertex {
    Vec2 ndcPos;
    Vec4 color;
};

class VkPipelines {
public:
    bool create(VkDevice device, VkRenderPass renderPass, AAssetManager* assets);
    void destroy(VkDevice device);

    VkPipelineLayout sceneLayout() const { return mSceneLayout; }
    VkPipelineLayout hudLayout() const { return mHudLayout; }
    VkPipeline skyPipeline() const { return mSkyPipeline; }
    VkPipeline gridPipeline() const { return mGridPipeline; }
    VkPipeline blockPipeline() const { return mBlockPipeline; }
    VkPipeline hudPipeline() const { return mHudPipeline; }

private:
    VkPipelineLayout mSceneLayout = VK_NULL_HANDLE;
    VkPipelineLayout mHudLayout = VK_NULL_HANDLE;
    VkPipeline mSkyPipeline = VK_NULL_HANDLE;
    VkPipeline mGridPipeline = VK_NULL_HANDLE;
    VkPipeline mBlockPipeline = VK_NULL_HANDLE;
    VkPipeline mHudPipeline = VK_NULL_HANDLE;
};

}  // namespace owe::render
