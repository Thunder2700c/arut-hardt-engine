// SPDX-License-Identifier: MPL-2.0
#include "renderer/vk_pipelines.hpp"
#include "platform/logger.hpp"
#include "renderer/vk_shader_util.hpp"

#include <array>
#include <cstddef>

namespace owe::render {
namespace {

VkPipeline buildGraphicsPipeline(
    VkDevice device,
    VkRenderPass renderPass,
    VkPipelineLayout layout,
    VkShaderModule vert,
    VkShaderModule frag,
    const VkPipelineVertexInputStateCreateInfo& vertexInput,
    bool depthTest,
    bool depthWrite,
    bool alphaBlend,
    VkCullModeFlags cullMode,
    VkFrontFace frontFace
) {
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName = "main";

    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo vp{};
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rs{};
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = cullMode;
    rs.frontFace = frontFace;
    rs.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable = depthTest ? VK_TRUE : VK_FALSE;
    ds.depthWriteEnable = depthWrite ? VK_TRUE : VK_FALSE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState cbAtt{};
    cbAtt.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    if (alphaBlend) {
        cbAtt.blendEnable = VK_TRUE;
        cbAtt.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        cbAtt.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        cbAtt.colorBlendOp = VK_BLEND_OP_ADD;
        cbAtt.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        cbAtt.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        cbAtt.alphaBlendOp = VK_BLEND_OP_ADD;
    }

    VkPipelineColorBlendStateCreateInfo cb{};
    cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments = &cbAtt;

    std::array<VkDynamicState, 2> dynStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dyn{};
    dyn.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dyn.dynamicStateCount = static_cast<uint32_t>(dynStates.size());
    dyn.pDynamicStates = dynStates.data();

    VkGraphicsPipelineCreateInfo pci{};
    pci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pci.stageCount = 2;
    pci.pStages = stages;
    pci.pVertexInputState = &vertexInput;
    pci.pInputAssemblyState = &ia;
    pci.pViewportState = &vp;
    pci.pRasterizationState = &rs;
    pci.pMultisampleState = &ms;
    pci.pDepthStencilState = &ds;
    pci.pColorBlendState = &cb;
    pci.pDynamicState = &dyn;
    pci.layout = layout;
    pci.renderPass = renderPass;
    pci.subpass = 0;

    VkPipeline pipe = VK_NULL_HANDLE;
    if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pci, nullptr, &pipe) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    return pipe;
}

}  // namespace

bool VkPipelines::create(VkDevice device, VkRenderPass renderPass, AAssetManager* assets) {
    VkPushConstantRange sceneRange{};
    sceneRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    sceneRange.offset = 0;
    sceneRange.size = sizeof(ScenePushConstants);

    VkPipelineLayoutCreateInfo slci{};
    slci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    slci.pushConstantRangeCount = 1;
    slci.pPushConstantRanges = &sceneRange;
    if (vkCreatePipelineLayout(device, &slci, nullptr, &mSceneLayout) != VK_SUCCESS) {
        LOGE("Failed creating scene pipeline layout");
        return false;
    }

    VkPushConstantRange hudRange{};
    hudRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    hudRange.offset = 0;
    hudRange.size = sizeof(Mat4);

    VkPipelineLayoutCreateInfo hlci{};
    hlci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    hlci.pushConstantRangeCount = 1;
    hlci.pPushConstantRanges = &hudRange;
    if (vkCreatePipelineLayout(device, &hlci, nullptr, &mHudLayout) != VK_SUCCESS) {
        LOGE("Failed creating HUD pipeline layout");
        return false;
    }

    VkPipelineVertexInputStateCreateInfo emptyVi{};
    emptyVi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    // Sky pipeline (fullscreen triangle, no depth).
    VkShaderModule skyV = loadShaderModule(device, assets, "shaders/sky.vert.spv");
    VkShaderModule skyF = loadShaderModule(device, assets, "shaders/sky.frag.spv");
    if (!skyV || !skyF) return false;
    mSkyPipeline = buildGraphicsPipeline(
        device, renderPass, mSceneLayout, skyV, skyF, emptyVi,
        false, false, false, VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE
    );
    vkDestroyShaderModule(device, skyV, nullptr);
    vkDestroyShaderModule(device, skyF, nullptr);
    if (!mSkyPipeline) {
        LOGE("Failed creating sky pipeline");
        return false;
    }

    // Ground grid pipeline (generated quad, depth tested).
    VkShaderModule gridV = loadShaderModule(device, assets, "shaders/grid.vert.spv");
    VkShaderModule gridF = loadShaderModule(device, assets, "shaders/grid.frag.spv");
    if (!gridV || !gridF) return false;
    mGridPipeline = buildGraphicsPipeline(
        device, renderPass, mSceneLayout, gridV, gridF, emptyVi,
        true, true, false, VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE
    );
    vkDestroyShaderModule(device, gridV, nullptr);
    vkDestroyShaderModule(device, gridF, nullptr);
    if (!mGridPipeline) {
        LOGE("Failed creating grid pipeline");
        return false;
    }

    // Lit 3D reference block pipeline (Y-flipped Vulkan clip space -> CW front face).
    VkVertexInputBindingDescription blockBind{0, sizeof(BlockVertex), VK_VERTEX_INPUT_RATE_VERTEX};
    std::array<VkVertexInputAttributeDescription, 3> blockAttrs = {{
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(BlockVertex, pos)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(BlockVertex, normal)},
        {2, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(BlockVertex, color)},
    }};
    VkPipelineVertexInputStateCreateInfo blockVi{};
    blockVi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    blockVi.vertexBindingDescriptionCount = 1;
    blockVi.pVertexBindingDescriptions = &blockBind;
    blockVi.vertexAttributeDescriptionCount = static_cast<uint32_t>(blockAttrs.size());
    blockVi.pVertexAttributeDescriptions = blockAttrs.data();

    VkShaderModule blkV = loadShaderModule(device, assets, "shaders/ref_block.vert.spv");
    VkShaderModule blkF = loadShaderModule(device, assets, "shaders/ref_block.frag.spv");
    if (!blkV || !blkF) return false;
    mBlockPipeline = buildGraphicsPipeline(
        device, renderPass, mSceneLayout, blkV, blkF, blockVi,
        true, true, false, VK_CULL_MODE_BACK_BIT, VK_FRONT_FACE_CLOCKWISE
    );
    vkDestroyShaderModule(device, blkV, nullptr);
    vkDestroyShaderModule(device, blkF, nullptr);
    if (!mBlockPipeline) {
        LOGE("Failed creating ref_block pipeline");
        return false;
    }

    // Diagnostic HUD text pipeline (alpha-blended, pre-rotated in shader).
    VkVertexInputBindingDescription hudBind{0, sizeof(HudVertex), VK_VERTEX_INPUT_RATE_VERTEX};
    std::array<VkVertexInputAttributeDescription, 2> hudAttrs = {{
        {0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(HudVertex, ndcPos)},
        {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(HudVertex, color)},
    }};
    VkPipelineVertexInputStateCreateInfo hudVi{};
    hudVi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    hudVi.vertexBindingDescriptionCount = 1;
    hudVi.pVertexBindingDescriptions = &hudBind;
    hudVi.vertexAttributeDescriptionCount = static_cast<uint32_t>(hudAttrs.size());
    hudVi.pVertexAttributeDescriptions = hudAttrs.data();

    VkShaderModule hudV = loadShaderModule(device, assets, "shaders/hud_text.vert.spv");
    VkShaderModule hudF = loadShaderModule(device, assets, "shaders/hud_text.frag.spv");
    if (!hudV || !hudF) return false;
    mHudPipeline = buildGraphicsPipeline(
        device, renderPass, mHudLayout, hudV, hudF, hudVi,
        false, false, true, VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE
    );
    vkDestroyShaderModule(device, hudV, nullptr);
    vkDestroyShaderModule(device, hudF, nullptr);
    if (!mHudPipeline) {
        LOGE("Failed creating hud_text pipeline");
        return false;
    }

    LOGI("Graphics pipelines created (sky, grid, ref_block, hud_text)");
    return true;
}

void VkPipelines::destroy(VkDevice device) {
    if (mHudPipeline) { vkDestroyPipeline(device, mHudPipeline, nullptr); mHudPipeline = VK_NULL_HANDLE; }
    if (mBlockPipeline) { vkDestroyPipeline(device, mBlockPipeline, nullptr); mBlockPipeline = VK_NULL_HANDLE; }
    if (mGridPipeline) { vkDestroyPipeline(device, mGridPipeline, nullptr); mGridPipeline = VK_NULL_HANDLE; }
    if (mSkyPipeline) { vkDestroyPipeline(device, mSkyPipeline, nullptr); mSkyPipeline = VK_NULL_HANDLE; }
    if (mHudLayout) { vkDestroyPipelineLayout(device, mHudLayout, nullptr); mHudLayout = VK_NULL_HANDLE; }
    if (mSceneLayout) { vkDestroyPipelineLayout(device, mSceneLayout, nullptr); mSceneLayout = VK_NULL_HANDLE; }
}

}  // namespace owe::render
