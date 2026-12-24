// SPDX-License-Identifier: MPL-2.0
#include "platform/input_router.hpp"

#include <android/input.h>
#include <game-activity/GameActivityEvents.h>

#include <algorithm>
#include <cmath>

namespace owe::platform {
namespace {

bool insideLookRegion(const ControlScheme& scheme, InputLayer layer, float nx, float ny) {
    const std::string layerName = (layer == InputLayer::InVehicle) ? "InVehicle" : "OnFoot";
    const WidgetLayout* w = scheme.findWidget(layerName, "Look");
    if (!w) {
        return nx >= 0.45f;
    }
    return nx >= w->x && nx <= (w->x + w->w) && ny >= w->y && ny <= (w->y + w->h);
}

}  // namespace

void InputRouter::configure(const ControlScheme& scheme) {
    mScheme = scheme;
}

void InputRouter::setViewportSize(float width, float height) {
    mViewW = std::max(width, 1.0f);
    mViewH = std::max(height, 1.0f);
}

void InputRouter::setActiveLayer(InputLayer layer) {
    if (mLayer != layer) {
        mLayer = layer;
        resetAll();
    }
}

void InputRouter::resetAll() {
    mMovePointerId = -1;
    mMoveAnchorNorm = {};
    mMoveCurrent = {};
    mSprintLocked = false;
    mLookPointerId = -1;
    mLastLookPx = {};
    mLookDx.store(0.0f, std::memory_order_release);
    mLookDy.store(0.0f, std::memory_order_release);
    mSprintHeld = false;
    mCrouchHeld = false;
    mPrimaryHeld = false;
    mAimHeld = false;
    mHandbrakeHeld = false;
    mJumpQueued = false;
    mInteractQueued = false;
    mHolsterQueued = false;
    mExitVehicleQueued = false;
}

Vec2 InputRouter::applyRadialDeadzone(const Vec2& raw, float deadzone, float curve) {
    const float mag = raw.length();
    if (mag <= deadzone || deadzone >= 1.0f) {
        return {};
    }
    const float scaled = std::min((mag - deadzone) / (1.0f - deadzone), 1.0f);
    const float shaped = std::pow(scaled, std::max(0.1f, curve));
    return {raw.x / mag * shaped, raw.y / mag * shaped};
}

float InputRouter::applyLookCurve(float delta, float sensitivity) const {
    const float absD = std::fabs(delta);
    const float accel = std::max(1.0f, mScheme.tuning.lookAcceleration);
    const float curved = std::copysign(std::pow(absD, accel) / std::max(1.0f, std::pow(8.0f, accel - 1.0f)), delta);
    return curved * sensitivity;
}

void InputRouter::onMotionEvent(const GameActivityMotionEvent& event) {
    if ((event.source & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK && event.pointerCount > 0) {
        const GameActivityPointerAxes& p = event.pointers[0];
        const Vec2 leftStick{
            GameActivityPointerAxes_getAxisValue(&p, AMOTION_EVENT_AXIS_X),
            GameActivityPointerAxes_getAxisValue(&p, AMOTION_EVENT_AXIS_Y),
        };
        const Vec2 rightStick{
            GameActivityPointerAxes_getAxisValue(&p, AMOTION_EVENT_AXIS_Z),
            GameActivityPointerAxes_getAxisValue(&p, AMOTION_EVENT_AXIS_RZ),
        };
        mGamepadMove = applyRadialDeadzone(leftStick, mScheme.tuning.stickDeadzone, 1.1f);
        mGamepadLook = applyRadialDeadzone(rightStick, mScheme.tuning.stickDeadzone, 1.25f);
        if (mGamepadMove.length() > 0.01f || mGamepadLook.length() > 0.01f) {
            mGamepadActive = true;
        }
        return;
    }

    if (event.pointerCount == 0) {
        return;
    }

    const int32_t action = event.action;
    const int32_t masked = action & AMOTION_EVENT_ACTION_MASK;
    const int32_t ptrIndex = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
                             AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;

    auto resetLookOnly = [this]() {
        mLookPointerId = -1;
        mLastLookPx = {};
        mLookDx.store(0.0f, std::memory_order_release);
        mLookDy.store(0.0f, std::memory_order_release);
    };

    switch (masked) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN: {
            if (ptrIndex < 0 || static_cast<uint32_t>(ptrIndex) >= event.pointerCount) {
                break;
            }
            const GameActivityPointerAxes& ptr = event.pointers[ptrIndex];
            const float px = GameActivityPointerAxes_getX(&ptr);
            const float py = GameActivityPointerAxes_getY(&ptr);
            const float nx = px / mViewW;
            const float ny = py / mViewH;
            mGamepadActive = false;

            // Zero deltas on any new down event to guarantee zero residual spin.
            if (masked == AMOTION_EVENT_ACTION_DOWN) {
                mLookDx.store(0.0f, std::memory_order_release);
                mLookDy.store(0.0f, std::memory_order_release);
            }

            if (insideLookRegion(mScheme, mLayer, nx, ny) && mLookPointerId == -1) {
                mLookPointerId = ptr.id;
                mLastLookPx = {px, py};
                mLookDx.store(0.0f, std::memory_order_release);
                mLookDy.store(0.0f, std::memory_order_release);
            } else if (mMovePointerId == -1 && nx < 0.45f) {
                mMovePointerId = ptr.id;
                mMoveAnchorNorm = mScheme.tuning.floatingStick ? Vec2{nx, ny} : Vec2{0.15f, 0.72f};
                mMoveCurrent = {};
                mSprintLocked = false;
            }
            break;
        }
        case AMOTION_EVENT_ACTION_MOVE: {
            for (uint32_t i = 0; i < event.pointerCount; ++i) {
                const GameActivityPointerAxes& ptr = event.pointers[i];
                const float px = GameActivityPointerAxes_getX(&ptr);
                const float py = GameActivityPointerAxes_getY(&ptr);
                if (ptr.id == mLookPointerId) {
                    const float rawDx = px - mLastLookPx.x;
                    const float rawDy = py - mLastLookPx.y;
                    mLastLookPx = {px, py};
                    // Accumulate ONLY on ACTION_MOVE for the dedicated camera pointer.
                    const float dx = applyLookCurve(rawDx, mScheme.tuning.lookSensitivityX);
                    const float dy = applyLookCurve(rawDy, mScheme.tuning.lookSensitivityY);
                    mLookDx.store(mLookDx.load(std::memory_order_relaxed) + dx, std::memory_order_release);
                    mLookDy.store(mLookDy.load(std::memory_order_relaxed) + dy, std::memory_order_release);
                } else if (ptr.id == mMovePointerId) {
                    const float stickRadius = 0.09f;
                    const Vec2 normDelta{
                        (px / mViewW - mMoveAnchorNorm.x) / stickRadius,
                        (py / mViewH - mMoveAnchorNorm.y) / stickRadius,
                    };
                    const float rawMag = normDelta.length();
                    mSprintLocked = (rawMag >= mScheme.tuning.sprintLockThreshold && normDelta.y < -0.5f);
                    mMoveCurrent = applyRadialDeadzone(normDelta, mScheme.tuning.stickDeadzone, 1.0f);
                }
            }
            break;
        }
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_POINTER_UP: {
            if (ptrIndex >= 0 && static_cast<uint32_t>(ptrIndex) < event.pointerCount) {
                const int32_t releasedId = event.pointers[ptrIndex].id;
                if (releasedId == mLookPointerId) {
                    resetLookOnly();
                }
                if (releasedId == mMovePointerId) {
                    mMovePointerId = -1;
                    mMoveCurrent = {};
                    mSprintLocked = false;
                }
            }
            if (masked == AMOTION_EVENT_ACTION_UP) {
                resetLookOnly();
                mMovePointerId = -1;
                mMoveCurrent = {};
                mSprintLocked = false;
            }
            break;
        }
        case AMOTION_EVENT_ACTION_CANCEL:
            resetAll();
            break;
        default:
            break;
    }
}

void InputRouter::onKeyEvent(const GameActivityKeyEvent& event) {
    const bool down = (event.action == AKEY_EVENT_ACTION_DOWN && event.repeatCount == 0);
    const bool up = (event.action == AKEY_EVENT_ACTION_UP);
    if (!down && !up) {
        return;
    }
    mGamepadActive = true;
    switch (event.keyCode) {
        case AKEYCODE_BUTTON_A:
            if (down) mJumpQueued = true;
            break;
        case AKEYCODE_BUTTON_B:
            mCrouchHeld = down;
            break;
        case AKEYCODE_BUTTON_X:
            if (down) mInteractQueued = true;
            break;
        case AKEYCODE_BUTTON_Y:
            if (down) mExitVehicleQueued = true;
            break;
        case AKEYCODE_BUTTON_R1:
        case AKEYCODE_BUTTON_THUMBL:
            mSprintHeld = down;
            break;
        case AKEYCODE_BUTTON_L2:
            mAimHeld = down;
            break;
        case AKEYCODE_BUTTON_R2:
            mPrimaryHeld = down;
            break;
        case AKEYCODE_BUTTON_L1:
            if (down) mHolsterQueued = true;
            break;
        default:
            break;
    }
}

ActionState InputRouter::consumeFrameActions() {
    ActionState out{};
    out.move = mGamepadActive ? mGamepadMove : mMoveCurrent;
    out.lookDelta.x = mLookDx.exchange(0.0f, std::memory_order_acq_rel);
    out.lookDelta.y = mLookDy.exchange(0.0f, std::memory_order_acq_rel);
    if (mGamepadActive) {
        out.lookDelta.x += mGamepadLook.x * mScheme.tuning.lookSensitivityX * 14.0f;
        out.lookDelta.y += mGamepadLook.y * mScheme.tuning.lookSensitivityY * 14.0f;
    }
    out.sprint = mSprintHeld || mSprintLocked;
    out.crouchHeld = mCrouchHeld;
    out.primaryAction = mPrimaryHeld;
    out.aimHeld = mAimHeld;
    out.handbrake = mHandbrakeHeld;
    out.jumpPressed = mJumpQueued;
    out.interactPressed = mInteractQueued;
    out.holsterTogglePressed = mHolsterQueued;
    out.exitVehiclePressed = mExitVehicleQueued;
    out.gamepadActive = mGamepadActive;

    mJumpQueued = false;
    mInteractQueued = false;
    mHolsterQueued = false;
    mExitVehicleQueued = false;
    return out;
}

}  // namespace owe::platform
