// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "core/math_types.hpp"
#include "platform/control_scheme.hpp"

#include <atomic>
#include <cstdint>

struct GameActivityMotionEvent;
struct GameActivityKeyEvent;

namespace owe::platform {

enum class InputLayer : uint8_t {
    OnFoot = 0,
    InVehicle = 1,
};

struct ActionState {
    Vec2 move{};
    Vec2 lookDelta{};
    bool sprint = false;
    bool jumpPressed = false;
    bool crouchHeld = false;
    bool primaryAction = false;
    bool aimHeld = false;
    bool interactPressed = false;
    bool holsterTogglePressed = false;
    float throttle = 0.0f;
    float brakeReverse = 0.0f;
    float steer = 0.0f;
    bool handbrake = false;
    bool exitVehiclePressed = false;
    bool gamepadActive = false;
};

class InputRouter {
public:
    void configure(const ControlScheme& scheme);
    void setViewportSize(float width, float height);
    void setActiveLayer(InputLayer layer);

    void onMotionEvent(const GameActivityMotionEvent& event);
    void onKeyEvent(const GameActivityKeyEvent& event);

    // Must be called on pause, resume, focus loss, and surface recreate.
    void resetAll();

    // Consumes accumulated look deltas atomically via exchange(0.0f) once per frame.
    ActionState consumeFrameActions();

private:
    static Vec2 applyRadialDeadzone(const Vec2& raw, float deadzone, float curve);
    float applyLookCurve(float delta, float sensitivity) const;

    ControlScheme mScheme{};
    InputLayer mLayer = InputLayer::OnFoot;
    float mViewW = 1920.0f;
    float mViewH = 1080.0f;

    // Dedicated pointer-ID isolation prevents move/look cross-talk and stuck spin.
    int32_t mMovePointerId = -1;
    Vec2 mMoveAnchorNorm{};
    Vec2 mMoveCurrent{};
    bool mSprintLocked = false;

    int32_t mLookPointerId = -1;
    Vec2 mLastLookPx{};
    std::atomic<float> mLookDx{0.0f};
    std::atomic<float> mLookDy{0.0f};

    Vec2 mGamepadMove{};
    Vec2 mGamepadLook{};
    bool mGamepadActive = false;

    bool mSprintHeld = false;
    bool mCrouchHeld = false;
    bool mPrimaryHeld = false;
    bool mAimHeld = false;
    bool mHandbrakeHeld = false;
    bool mJumpQueued = false;
    bool mInteractQueued = false;
    bool mHolsterQueued = false;
    bool mExitVehicleQueued = false;
};

}  // namespace owe::platform
