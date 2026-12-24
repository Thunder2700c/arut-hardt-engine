// SPDX-License-Identifier: MPL-2.0
#include "renderer/vk_debug_hud.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>

namespace owe::render {
namespace {

// Compact 5x7 bitmap font for uppercase ASCII (32..95). Each row uses low 5 bits.
const uint8_t* glyphRows(char ch) {
    static constexpr uint8_t kSpace[7] = {0,0,0,0,0,0,0};
    static constexpr uint8_t kFonts[64][7] = {
        {0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // ' '
        {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, // '!'
        {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00}, // '"'
        {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00}, // '#'
        {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, // '$'
        {0x18,0x19,0x02,0x04,0x08,0x13,0x03}, // '%'
        {0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}, // '&'
        {0x04,0x04,0x00,0x00,0x00,0x00,0x00}, // '\''
        {0x02,0x04,0x08,0x08,0x08,0x04,0x02}, // '('
        {0x08,0x04,0x02,0x02,0x02,0x04,0x08}, // ')'
        {0x00,0x04,0x15,0x0E,0x15,0x04,0x00}, // '*'
        {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, // '+'
        {0x00,0x00,0x00,0x00,0x04,0x04,0x08}, // ','
        {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, // '-'
        {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}, // '.'
        {0x01,0x02,0x02,0x04,0x08,0x08,0x10}, // '/'
        {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // '0'
        {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // '1'
        {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, // '2'
        {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, // '3'
        {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // '4'
        {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // '5'
        {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // '6'
        {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // '7'
        {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // '8'
        {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, // '9'
        {0x00,0x04,0x04,0x00,0x04,0x04,0x00}, // ':'
        {0x00,0x04,0x04,0x00,0x04,0x04,0x08}, // ';'
        {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, // '<'
        {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, // '='
        {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, // '>'
        {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, // '?'
        {0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}, // '@'
        {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, // 'A'
        {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // 'B'
        {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // 'C'
        {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}, // 'D'
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // 'E'
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // 'F'
        {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, // 'G'
        {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // 'H'
        {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // 'I'
        {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, // 'J'
        {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // 'K'
        {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // 'L'
        {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // 'M'
        {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, // 'N'
        {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // 'O'
        {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // 'P'
        {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // 'Q'
        {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // 'R'
        {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, // 'S'
        {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // 'T'
        {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // 'U'
        {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, // 'V'
        {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, // 'W'
        {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // 'X'
        {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, // 'Y'
        {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, // 'Z'
        {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, // '['
        {0x10,0x08,0x08,0x04,0x02,0x02,0x01}, // '\\'
        {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, // ']'
        {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, // '^'
        {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}, // '_'
    };
    const int upper = std::toupper(static_cast<unsigned char>(ch));
    if (upper < 32 || upper > 95) {
        return kSpace;
    }
    return kFonts[upper - 32];
}

constexpr size_t kMaxHudVertices = 24000;

}  // namespace

bool VkDebugHud::init(VkAllocator& alloc) {
    for (uint32_t i = 0; i < kFrameSlots; ++i) {
        if (!alloc.createHostVisibleBuffer(
                kMaxHudVertices * sizeof(HudVertex),
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                nullptr,
                mVertexBuffers[i])) {
            return false;
        }
        mVertexCounts[i] = 0;
    }
    return true;
}

void VkDebugHud::shutdown(VkAllocator& alloc) {
    for (uint32_t i = 0; i < kFrameSlots; ++i) {
        alloc.destroyBuffer(mVertexBuffers[i]);
        mVertexCounts[i] = 0;
    }
    mVertices.clear();
}

void VkDebugHud::pushRect(
    std::vector<HudVertex>& verts,
    float x0, float y0, float x1, float y1,
    uint32_t logicalW, uint32_t logicalH,
    const Vec4& color
) {
    if (verts.size() + 6 > kMaxHudVertices) {
        return;
    }
    // Logical screen pixels (origin top-left) -> Vulkan NDC (Y down, [-1, 1]).
    const float nx0 = (x0 / static_cast<float>(logicalW)) * 2.0f - 1.0f;
    const float nx1 = (x1 / static_cast<float>(logicalW)) * 2.0f - 1.0f;
    const float ny0 = (y0 / static_cast<float>(logicalH)) * 2.0f - 1.0f;
    const float ny1 = (y1 / static_cast<float>(logicalH)) * 2.0f - 1.0f;
    verts.push_back({{nx0, ny0}, color});
    verts.push_back({{nx1, ny0}, color});
    verts.push_back({{nx1, ny1}, color});
    verts.push_back({{nx0, ny0}, color});
    verts.push_back({{nx1, ny1}, color});
    verts.push_back({{nx0, ny1}, color});
}

void VkDebugHud::rebuildText(
    VkAllocator& alloc,
    uint32_t slot,
    uint32_t logicalW,
    uint32_t logicalH,
    const std::vector<std::string>& lines
) {
    if (slot >= kFrameSlots || logicalW == 0 || logicalH == 0 ||
        mVertexBuffers[slot].buffer == VK_NULL_HANDLE) {
        return;
    }
    mVertices.clear();

    const float scale = std::max(2.0f, std::floor(static_cast<float>(logicalH) / 360.0f));
    const float glyphW = 5.0f * scale;
    const float glyphH = 7.0f * scale;
    const float advX = 6.0f * scale;
    const float lineStep = 10.0f * scale;
    const float padX = 12.0f * (scale * 0.5f);
    const float padY = 8.0f * (scale * 0.5f);
    const float startX = 28.0f;
    const float startY = 24.0f;

    size_t maxChars = 0;
    for (const auto& line : lines) {
        maxChars = std::max(maxChars, line.size());
    }
    const float boxW = static_cast<float>(maxChars) * advX + padX * 2.0f;
    const float boxH = static_cast<float>(lines.size()) * lineStep + padY * 2.0f;

    // Translucent dark backdrop card with a crisp coral accent left bar.
    pushRect(mVertices, startX, startY, startX + boxW, startY + boxH,
             logicalW, logicalH, {0.03f, 0.04f, 0.07f, 0.62f});
    pushRect(mVertices, startX, startY, startX + 4.0f, startY + boxH,
             logicalW, logicalH, {0.98f, 0.44f, 0.34f, 0.92f});

    for (size_t li = 0; li < lines.size(); ++li) {
        const std::string& line = lines[li];
        const float py = startY + padY + static_cast<float>(li) * lineStep;
        const Vec4 textCol = (li == 0)
            ? Vec4{1.0f, 0.86f, 0.62f, 0.96f}
            : Vec4{0.90f, 0.94f, 0.98f, 0.92f};

        for (size_t ci = 0; ci < line.size(); ++ci) {
            const float px = startX + padX + static_cast<float>(ci) * advX;
            const uint8_t* rows = glyphRows(line[ci]);
            for (int r = 0; r < 7; ++r) {
                const uint8_t bits = rows[r];
                for (int c = 0; c < 5; ++c) {
                    if ((bits & (1u << (4 - c))) != 0) {
                        const float x0 = px + static_cast<float>(c) * scale;
                        const float y0 = py + static_cast<float>(r) * scale;
                        pushRect(mVertices, x0, y0, x0 + scale, y0 + scale,
                                 logicalW, logicalH, textCol);
                    }
                }
            }
        }
    }
    (void)glyphW;
    (void)glyphH;

    const uint32_t vertCount = static_cast<uint32_t>(mVertices.size());
    mVertexCounts[slot] = vertCount;
    void* mapped = nullptr;
    if (vertCount > 0 && vmaMapMemory(alloc.handle(), mVertexBuffers[slot].allocation, &mapped) == VK_SUCCESS) {
        const VkDeviceSize byteSize = vertCount * sizeof(HudVertex);
        std::memcpy(mapped, mVertices.data(), static_cast<size_t>(byteSize));
        vmaFlushAllocation(alloc.handle(), mVertexBuffers[slot].allocation, 0, byteSize);
        vmaUnmapMemory(alloc.handle(), mVertexBuffers[slot].allocation);
    }
}

void VkDebugHud::draw(VkCommandBuffer cmd, uint32_t slot, VkPipelineLayout layout, const Mat4& preRotation) const {
    if (slot >= kFrameSlots || mVertexCounts[slot] == 0 ||
        mVertexBuffers[slot].buffer == VK_NULL_HANDLE) {
        return;
    }
    vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(Mat4), &preRotation);
    const VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &mVertexBuffers[slot].buffer, &offset);
    vkCmdDraw(cmd, mVertexCounts[slot], 1, 0, 0);
}

}  // namespace owe::render
