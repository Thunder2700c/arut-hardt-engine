// SPDX-License-Identifier: MPL-2.0
#include "camera_rig.hpp"

#include <algorithm>
#include <cmath>

namespace owe::game {

void CameraRig::reset() {
    mTarget = {0.0f, 1.8f, 0.0f};
    mYawDeg = 28.0f;
    mPitchDeg = -12.0f;
    mDistance = 11.5f;
    mPosition = {0.0f, 3.6f, 10.5f};
}

void CameraRig::update(const platform::ActionState& actions, float dt) {
    // Zero auto-orbit / turntable spin: yaw & pitch respond strictly to consumed input deltas.
    mYawDeg -= actions.lookDelta.x;
    mPitchDeg = std::clamp(mPitchDeg - actions.lookDelta.y, -68.0f, 22.0f);

    if (mYawDeg > 360.0f || mYawDeg < -360.0f) {
        mYawDeg = std::fmod(mYawDeg, 360.0f);
    }

    const float yawRad = degToRad(mYawDeg);
    const float pitchRad = degToRad(mPitchDeg);

    const Vec3 forwardXZ = normalize({-std::sin(yawRad), 0.0f, -std::cos(yawRad)});
    const Vec3 rightXZ = normalize({std::cos(yawRad), 0.0f, -std::sin(yawRad)});

    const float moveSpeed = actions.sprint ? 12.0f : 6.0f;
    if (actions.move.length() > 0.0f) {
        // Screen-space stick Y is negative upward -> forward.
        mTarget += (forwardXZ * (-actions.move.y) + rightXZ * actions.move.x) * (moveSpeed * dt);
        mTarget.x = std::clamp(mTarget.x, -45.0f, 45.0f);
        mTarget.z = std::clamp(mTarget.z, -45.0f, 45.0f);
    }

    const Vec3 orbitOffset{
        std::sin(yawRad) * std::cos(pitchRad) * mDistance,
        -std::sin(pitchRad) * mDistance,
        std::cos(yawRad) * std::cos(pitchRad) * mDistance,
    };
    Vec3 desiredPos = mTarget + orbitOffset;
    desiredPos.y = std::max(desiredPos.y, 0.75f);

    const float smooth = expSmoothAlpha(10.0f, dt);
    mPosition = mPosition + (desiredPos - mPosition) * smooth;
}

Mat4 CameraRig::viewMatrix() const {
    return Mat4::lookAt(mPosition, mTarget, {0.0f, 1.0f, 0.0f});
}

}  // namespace owe::game
