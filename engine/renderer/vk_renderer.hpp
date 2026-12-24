// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "core/math_types.hpp"
#include "m0_scene.hpp"
#include "renderer/vk_allocator.hpp"
#include "renderer/vk_context.hpp"
#include "renderer/vk_debug_hud.hpp"
#include "renderer/vk_pipelines.hpp"
#include "renderer/vk_swapchain.hpp"

#include <android/asset_manager.h>
#include <android/native_window.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace owe::render {

class VkRenderer {
public:
    bool init(ANativeWindow* window, AAssetManager* assets, const game::M0Scene& scene, bool debugValidation);
    bool onSurfaceLost();
    bool onSurfaceReady(ANativeWindow* window);
    void shutdown();

    void drawFrame(
        const Mat4& view,
        const Vec3& camPos,
        const game::M0Scene& scene,
        const std::vector<std::string>& hudLines,
        bool refreshHud
    );

    uint32_t logicalWidth() const { return mSwapchain.logicalExtent().width; }
    uint32_t logicalHeight() const { return mSwapchain.logicalExtent().height; }
    const std::string& gpuName() const { return mCtx.gpuName(); }
    const std::string& vulkanVersion() const { return mCtx.vulkanVersionString(); }
    bool isReady() const { return mReady; }

private:
    bool createCommandAndSyncObjects();
    void destroyCommandAndSyncObjects();
    bool recreateSwapchain(uint32_t fallbackW, uint32_t fallbackH);

    static constexpr uint32_t kMaxFramesInFlight = 2;

    ANativeWindow* mWindow = nullptr;
    AAssetManager* mAssets = nullptr;
    bool mReady = false;
    bool mNeedsRecreate = false;

    VkContext mCtx{};
    VkAllocator mAllocator{};
    VkSwapchain mSwapchain{};
    VkPipelines mPipelines{};
    VkDebugHud mHud{};
    std::vector<std::string> mCachedHudLines;
    std::array<bool, kMaxFramesInFlight> mHudDirty = {true, true};

    GpuBuffer mBlockVertexBuffer{};
    uint32_t mBlockVertexCount = 0;

    VkCommandPool mCmdPool = VK_NULL_HANDLE;
    std::array<VkCommandBuffer, kMaxFramesInFlight> mCmdBuffers{};
    std::array<VkSemaphore, kMaxFramesInFlight> mImageAvailable{};
    std::array<VkFence, kMaxFramesInFlight> mInFlight{};
    std::vector<VkSemaphore> mRenderFinished;
    uint32_t mFrameIndex = 0;
};

}  // namespace owe::render
