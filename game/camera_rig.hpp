// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "core/math_types.hpp"
#include "platform/input_router.hpp"

namespace owe::game {

class CameraRig {
public:
    void reset();
    void update(const platform::ActionState& actions, float dt);

    Mat4 viewMatrix() const;
    Vec3 position() const { return mPosition; }
    float yawDeg() const { return mYawDeg; }
    float pitchDeg() const { return mPitchDeg; }

private:
    Vec3 mTarget{0.0f, 1.8f, 0.0f};
    Vec3 mPosition{0.0f, 3.6f, 10.5f};
    float mYawDeg = 28.0f;
    float mPitchDeg = -12.0f;
    float mDistance = 11.5f;
};

}  // namespace owe::game
