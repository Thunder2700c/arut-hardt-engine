// SPDX-License-Identifier: MPL-2.0
#include "renderer/vk_renderer.hpp"
#include "platform/logger.hpp"

#include <algorithm>
#include <array>

namespace owe::render {

bool VkRenderer::init(
    ANativeWindow* window,
    AAssetManager* assets,
    const game::M0Scene& scene,
    bool debugValidation
) {
    mWindow = window;
    mAssets = assets;

    if (!mCtx.init(window, debugValidation)) {
        return false;
    }
    if (!mAllocator.init(mCtx.instance(), mCtx.physicalDevice(), mCtx.device(), mCtx.apiVersion())) {
        return false;
    }

    const uint32_t winW = static_cast<uint32_t>(std::max(1, ANativeWindow_getWidth(window)));
    const uint32_t winH = static_cast<uint32_t>(std::max(1, ANativeWindow_getHeight(window)));
    if (!mSwapchain.create(mCtx, mAllocator, winW, winH)) {
        return false;
    }
    if (!mPipelines.create(mCtx.device(), mSwapchain.renderPass(), mAssets)) {
        return false;
    }
    if (!mHud.init(mAllocator)) {
        return false;
    }

    const auto& verts = scene.blockVertices();
    if (!mAllocator.createHostVisibleBuffer(
            verts.size() * sizeof(BlockVertex),
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            verts.data(),
            mBlockVertexBuffer)) {
        return false;
    }
    mBlockVertexCount = static_cast<uint32_t>(verts.size());

    if (!createCommandAndSyncObjects()) {
        return false;
    }

    mReady = true;
    mNeedsRecreate = false;
    mHudDirty = {true, true};
    return true;
}

bool VkRenderer::createCommandAndSyncObjects() {
    VkCommandPoolCreateInfo pci{};
    pci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = mCtx.graphicsFamily();
    if (vkCreateCommandPool(mCtx.device(), &pci, nullptr, &mCmdPool) != VK_SUCCESS) {
        LOGE("vkCreateCommandPool failed");
        return false;
    }

    VkCommandBufferAllocateInfo cbai{};
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = mCmdPool;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = kMaxFramesInFlight;
    if (vkAllocateCommandBuffers(mCtx.device(), &cbai, mCmdBuffers.data()) != VK_SUCCESS) {
        LOGE("vkAllocateCommandBuffers failed");
        return false;
    }

    VkSemaphoreCreateInfo sci{};
    sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fci{};
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (uint32_t i = 0; i < kMaxFramesInFlight; ++i) {
        if (vkCreateSemaphore(mCtx.device(), &sci, nullptr, &mImageAvailable[i]) != VK_SUCCESS ||
            vkCreateFence(mCtx.device(), &fci, nullptr, &mInFlight[i]) != VK_SUCCESS) {
            LOGE("Failed creating frame sync objects");
            return false;
        }
    }

    mRenderFinished.resize(mSwapchain.imageCount(), VK_NULL_HANDLE);
    for (size_t i = 0; i < mRenderFinished.size(); ++i) {
        if (vkCreateSemaphore(mCtx.device(), &sci, nullptr, &mRenderFinished[i]) != VK_SUCCESS) {
            LOGE("Failed creating renderFinished semaphore");
            return false;
        }
    }
    return true;
}

void VkRenderer::destroyCommandAndSyncObjects() {
    VkDevice dev = mCtx.device();
    if (dev == VK_NULL_HANDLE) return;
    for (VkSemaphore s : mRenderFinished) {
        if (s != VK_NULL_HANDLE) vkDestroySemaphore(dev, s, nullptr);
    }
    mRenderFinished.clear();
    for (uint32_t i = 0; i < kMaxFramesInFlight; ++i) {
        if (mImageAvailable[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(dev, mImageAvailable[i], nullptr);
            mImageAvailable[i] = VK_NULL_HANDLE;
        }
        if (mInFlight[i] != VK_NULL_HANDLE) {
            vkDestroyFence(dev, mInFlight[i], nullptr);
            mInFlight[i] = VK_NULL_HANDLE;
        }
    }
    if (mCmdPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(dev, mCmdPool, nullptr);
        mCmdPool = VK_NULL_HANDLE;
    }
}

bool VkRenderer::recreateSwapchain(uint32_t fallbackW, uint32_t fallbackH) {
    if (!mWindow || mCtx.device() == VK_NULL_HANDLE) {
        return false;
    }
    vkDeviceWaitIdle(mCtx.device());
    mPipelines.destroy(mCtx.device());
    mSwapchain.destroy(mCtx.device(), mAllocator);

    if (!mSwapchain.create(mCtx, mAllocator, fallbackW, fallbackH)) {
        return false;
    }
    if (!mPipelines.create(mCtx.device(), mSwapchain.renderPass(), mAssets)) {
        return false;
    }

    for (VkSemaphore s : mRenderFinished) {
        if (s != VK_NULL_HANDLE) vkDestroySemaphore(mCtx.device(), s, nullptr);
    }
    mRenderFinished.assign(mSwapchain.imageCount(), VK_NULL_HANDLE);
    VkSemaphoreCreateInfo sci{};
    sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    for (size_t i = 0; i < mRenderFinished.size(); ++i) {
        if (vkCreateSemaphore(mCtx.device(), &sci, nullptr, &mRenderFinished[i]) != VK_SUCCESS) {
            return false;
        }
    }
    mNeedsRecreate = false;
    mHudDirty = {true, true};
    return true;
}

bool VkRenderer::onSurfaceLost() {
    mReady = false;
    mWindow = nullptr;
    if (mCtx.device() == VK_NULL_HANDLE) {
        return true;
    }
    vkDeviceWaitIdle(mCtx.device());
    mPipelines.destroy(mCtx.device());
    mSwapchain.destroy(mCtx.device(), mAllocator);
    mCtx.destroySurface();
    return true;
}

bool VkRenderer::onSurfaceReady(ANativeWindow* window) {
    if (!window) {
        return false;
    }
    mWindow = window;
    if (mCtx.device() == VK_NULL_HANDLE) {
        return false;
    }
    if (!mCtx.recreateSurface(window)) {
        return false;
    }
    const uint32_t winW = static_cast<uint32_t>(std::max(1, ANativeWindow_getWidth(window)));
    const uint32_t winH = static_cast<uint32_t>(std::max(1, ANativeWindow_getHeight(window)));
    if (!mSwapchain.create(mCtx, mAllocator, winW, winH)) {
        return false;
    }
    if (!mPipelines.create(mCtx.device(), mSwapchain.renderPass(), mAssets)) {
        return false;
    }
    for (VkSemaphore s : mRenderFinished) {
        if (s != VK_NULL_HANDLE) vkDestroySemaphore(mCtx.device(), s, nullptr);
    }
    mRenderFinished.assign(mSwapchain.imageCount(), VK_NULL_HANDLE);
    VkSemaphoreCreateInfo sci{};
    sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    for (size_t i = 0; i < mRenderFinished.size(); ++i) {
        if (vkCreateSemaphore(mCtx.device(), &sci, nullptr, &mRenderFinished[i]) != VK_SUCCESS) {
            return false;
        }
    }
    mReady = true;
    mNeedsRecreate = false;
    mHudDirty = {true, true};
    return true;
}

void VkRenderer::drawFrame(
    const Mat4& view,
    const Vec3& camPos,
    const game::M0Scene& scene,
    const std::vector<std::string>& hudLines,
    bool refreshHud
) {
    if (!mReady || !mWindow) {
        return;
    }
    if (mNeedsRecreate) {
        const uint32_t winW = static_cast<uint32_t>(std::max(1, ANativeWindow_getWidth(mWindow)));
        const uint32_t winH = static_cast<uint32_t>(std::max(1, ANativeWindow_getHeight(mWindow)));
        if (!recreateSwapchain(winW, winH)) {
            return;
        }
    }

    VkDevice dev = mCtx.device();
    vkWaitForFences(dev, 1, &mInFlight[mFrameIndex], VK_TRUE, UINT64_MAX);

    uint32_t imageIndex = 0;
    const VkResult acq = vkAcquireNextImageKHR(
        dev, mSwapchain.handle(), UINT64_MAX, mImageAvailable[mFrameIndex], VK_NULL_HANDLE, &imageIndex
    );
    if (acq == VK_ERROR_OUT_OF_DATE_KHR) {
        mNeedsRecreate = true;
        return;
    }
    if (acq != VK_SUCCESS && acq != VK_SUBOPTIMAL_KHR) {
        return;
    }

    vkResetFences(dev, 1, &mInFlight[mFrameIndex]);
    if (refreshHud && !hudLines.empty()) {
        mCachedHudLines = hudLines;
        mHudDirty = {true, true};
    }
    if (mHudDirty[mFrameIndex] && !mCachedHudLines.empty()) {
        mHud.rebuildText(
            mAllocator, mFrameIndex,
            mSwapchain.logicalExtent().width, mSwapchain.logicalExtent().height,
            mCachedHudLines
        );
        mHudDirty[mFrameIndex] = false;
    }

    VkCommandBuffer cmd = mCmdBuffers[mFrameIndex];
    vkResetCommandBuffer(cmd, 0);

    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cmd, &bi);

    std::array<VkClearValue, 2> clears{};
    clears[0].color = {{0.06f, 0.14f, 0.28f, 1.0f}};
    clears[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo rpbi{};
    rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass = mSwapchain.renderPass();
    rpbi.framebuffer = mSwapchain.framebuffer(imageIndex);
    rpbi.renderArea.extent = mSwapchain.extent();
    rpbi.clearValueCount = static_cast<uint32_t>(clears.size());
    rpbi.pClearValues = clears.data();

    vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport vp{};
    vp.width = static_cast<float>(mSwapchain.extent().width);
    vp.height = static_cast<float>(mSwapchain.extent().height);
    vp.minDepth = 0.0f;
    vp.maxDepth = 1.0f;
    VkRect2D scissor{{0, 0}, mSwapchain.extent()};
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    const Mat4 preRot = Mat4::preRotationMatrix(mSwapchain.preTransform());
    const Mat4 proj = Mat4::perspectiveVulkan(degToRad(58.0f), mSwapchain.logicalAspect(), 0.2f, 220.0f);
    const Mat4 viewProjPreRot = Mat4::multiply(preRot, Mat4::multiply(proj, view));
    const Mat4 invViewProjPreRot = Mat4::inverse(viewProjPreRot);
    const float srgbFlag = mSwapchain.needsManualSrgbEncode() ? 1.0f : 0.0f;

    ScenePushConstants skyPush{};
    skyPush.matrix = invViewProjPreRot;
    skyPush.camPosSrgb = {camPos.x, camPos.y, camPos.z, srgbFlag};
    skyPush.sunDirIntensity = {scene.sunDirection().x, scene.sunDirection().y, scene.sunDirection().z, scene.sunIntensity()};

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mPipelines.skyPipeline());
    vkCmdPushConstants(cmd, mPipelines.sceneLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(ScenePushConstants), &skyPush);
    vkCmdDraw(cmd, 3, 1, 0, 0);

    ScenePushConstants worldPush = skyPush;
    worldPush.matrix = viewProjPreRot;

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mPipelines.gridPipeline());
    vkCmdPushConstants(cmd, mPipelines.sceneLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(ScenePushConstants), &worldPush);
    vkCmdDraw(cmd, 6, 1, 0, 0);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mPipelines.blockPipeline());
    vkCmdPushConstants(cmd, mPipelines.sceneLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(ScenePushConstants), &worldPush);
    const VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &mBlockVertexBuffer.buffer, &offset);
    vkCmdDraw(cmd, mBlockVertexCount, 1, 0, 0);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mPipelines.hudPipeline());
    mHud.draw(cmd, mFrameIndex, mPipelines.hudLayout(), preRot);

    vkCmdEndRenderPass(cmd);
    vkEndCommandBuffer(cmd);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = &mImageAvailable[mFrameIndex];
    si.pWaitDstStageMask = &waitStage;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &mRenderFinished[imageIndex];
    vkQueueSubmit(mCtx.graphicsQueue(), 1, &si, mInFlight[mFrameIndex]);

    VkPresentInfoKHR pi{};
    pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores = &mRenderFinished[imageIndex];
    pi.swapchainCount = 1;
    VkSwapchainKHR sc = mSwapchain.handle();
    pi.pSwapchains = &sc;
    pi.pImageIndices = &imageIndex;
    const VkResult pres = vkQueuePresentKHR(mCtx.presentQueue(), &pi);
    if (pres == VK_ERROR_OUT_OF_DATE_KHR || pres == VK_SUBOPTIMAL_KHR) {
        mNeedsRecreate = true;
    }

    mFrameIndex = (mFrameIndex + 1) % kMaxFramesInFlight;
}

void VkRenderer::shutdown() {
    mReady = false;
    if (mCtx.device() != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(mCtx.device());
    }
    destroyCommandAndSyncObjects();
    mHud.shutdown(mAllocator);
    mAllocator.destroyBuffer(mBlockVertexBuffer);
    mBlockVertexCount = 0;
    if (mCtx.device() != VK_NULL_HANDLE) {
        mPipelines.destroy(mCtx.device());
        mSwapchain.destroy(mCtx.device(), mAllocator);
    }
    mAllocator.shutdown();
    mCtx.shutdown();
}

}  // namespace owe::render
