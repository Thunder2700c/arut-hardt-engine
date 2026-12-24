// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "renderer/vk_allocator.hpp"
#include "renderer/vk_pipelines.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace owe::render {

class VkDebugHud {
public:
    static constexpr uint32_t kFrameSlots = 2;

    bool init(VkAllocator& alloc);
    void shutdown(VkAllocator& alloc);

    void rebuildText(
        VkAllocator& alloc,
        uint32_t slot,
        uint32_t logicalW,
        uint32_t logicalH,
        const std::vector<std::string>& lines
    );

    void draw(VkCommandBuffer cmd, uint32_t slot, VkPipelineLayout layout, const Mat4& preRotation) const;

private:
    static void pushRect(
        std::vector<HudVertex>& verts,
        float x0, float y0, float x1, float y1,
        uint32_t logicalW, uint32_t logicalH,
        const Vec4& color
    );

    std::vector<HudVertex> mVertices;
    std::array<GpuBuffer, kFrameSlots> mVertexBuffers{};
    std::array<uint32_t, kFrameSlots> mVertexCounts{};
};

}  // namespace owe::render
