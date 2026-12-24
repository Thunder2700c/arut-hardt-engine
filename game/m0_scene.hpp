// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "core/math_types.hpp"
#include "renderer/vk_pipelines.hpp"

#include <string>
#include <vector>

namespace owe::game {

class M0Scene {
public:
    M0Scene();

    const std::string& sceneName() const { return mSceneName; }
    const std::string& animStatus() const { return mAnimStatus; }
    Vec3 sunDirection() const { return mSunDir; }
    float sunIntensity() const { return mSunIntensity; }
    const std::vector<render::BlockVertex>& blockVertices() const { return mVertices; }

private:
    void addBox(const Vec3& center, const Vec3& halfExtents, const Vec3& color);

    std::string mSceneName = "M0_COASTAL_GRID";
    std::string mAnimStatus = "NONE (M0_STATIC)";
    Vec3 mSunDir = normalize({0.58f, 0.34f, -0.74f});
    float mSunIntensity = 1.15f;
    std::vector<render::BlockVertex> mVertices;
};

}  // namespace owe::game
