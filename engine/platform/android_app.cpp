// SPDX-License-Identifier: MPL-2.0
#include "platform/android_app.hpp"

#include "camera_rig.hpp"
#include "m0_scene.hpp"
#include "platform/control_scheme.hpp"
#include "platform/input_router.hpp"
#include "platform/logger.hpp"
#include "renderer/vk_renderer.hpp"

#include <android/input.h>
#include <game-activity/GameActivity.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

namespace owe::platform {
namespace {

struct EngineState {
    struct android_app* app = nullptr;
    ControlScheme controls{};
    InputRouter input{};
    game::M0Scene scene{};
    game::CameraRig camera{};
    render::VkRenderer renderer{};

    bool initialized = false;
    bool hasFocus = false;
    bool shuttingDown = false;
    float fpsSmoothed = 60.0f;
    float frameMsSmoothed = 16.67f;
    double hudAccumSec = 1.0;
    int lastThermal = -1;
};

int queryThermalStatusJni(struct android_app* app) {
    if (!app || !app->activity || !app->activity->vm || !app->activity->javaGameActivity) {
        return -1;
    }
    JavaVM* vm = app->activity->vm;
    JNIEnv* env = nullptr;
    bool didAttach = false;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
            return -1;
        }
        didAttach = true;
    }

    int status = -1;
    jclass cls = env->GetObjectClass(app->activity->javaGameActivity);
    if (cls) {
        jmethodID mid = env->GetMethodID(cls, "queryThermalStatus", "()I");
        if (mid) {
            status = static_cast<int>(env->CallIntMethod(app->activity->javaGameActivity, mid));
        }
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            status = -1;
        }
        env->DeleteLocalRef(cls);
    }

    if (didAttach) {
        vm->DetachCurrentThread();
    }
    return status;
}

void pushDiagnosticsAndExport(EngineState& st) {
    RuntimeDiagnostics diag{};
    diag.gpuName = st.renderer.gpuName();
    diag.vulkanVersion = st.renderer.vulkanVersion();
    diag.activeScene = st.scene.sceneName();
    diag.activeAnim = st.scene.animStatus();
    diag.fps = st.fpsSmoothed;
    diag.frameTimeMs = st.frameMsSmoothed;
    diag.thermalStatus = queryThermalStatusJni(st.app);
    st.lastThermal = diag.thermalStatus;
    Logger::instance().setDiagnostics(diag);
    if (st.app && st.app->activity) {
        Logger::instance().exportToDownloads(st.app->activity->vm, st.app->activity->javaGameActivity);
    }
}

bool motionEventFilter(const GameActivityMotionEvent* event) {
    if (!event) return false;
    const int32_t srcClass = event->source & AINPUT_SOURCE_CLASS_MASK;
    return (srcClass == AINPUT_SOURCE_CLASS_POINTER) || (srcClass == AINPUT_SOURCE_CLASS_JOYSTICK);
}

bool keyEventFilter(const GameActivityKeyEvent* event) {
    if (!event) return false;
    const int32_t src = event->source;
    return ((src & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD) ||
           ((src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK) ||
           ((src & AINPUT_SOURCE_DPAD) == AINPUT_SOURCE_DPAD);
}

void handleAppCmd(struct android_app* app, int32_t cmd) {
    auto* st = static_cast<EngineState*>(app->userData);
    if (!st) return;

    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window) {
                st->input.resetAll();
                if (!st->initialized) {
                    const bool ok = st->renderer.init(app->window, app->activity->assetManager, st->scene, true);
                    if (ok) {
                        st->initialized = true;
                        st->input.setViewportSize(
                            static_cast<float>(st->renderer.logicalWidth()),
                            static_cast<float>(st->renderer.logicalHeight())
                        );
                        LOGI("M0 renderer initialized successfully");
                    } else {
                        LOGE("M0 renderer init failed");
                    }
                } else {
                    st->renderer.onSurfaceReady(app->window);
                    st->input.setViewportSize(
                        static_cast<float>(st->renderer.logicalWidth()),
                        static_cast<float>(st->renderer.logicalHeight())
                    );
                }
                st->hudAccumSec = 1.0;
            }
            break;

        case APP_CMD_TERM_WINDOW:
            st->input.resetAll();
            st->renderer.onSurfaceLost();
            pushDiagnosticsAndExport(*st);
            break;

        case APP_CMD_GAINED_FOCUS:
            st->hasFocus = true;
            st->input.resetAll();
            break;

        case APP_CMD_LOST_FOCUS:
        case APP_CMD_PAUSE:
            st->hasFocus = false;
            st->input.resetAll();
            pushDiagnosticsAndExport(*st);
            break;

        case APP_CMD_RESUME:
            st->input.resetAll();
            st->hudAccumSec = 1.0;
            break;

        case APP_CMD_DESTROY:
            st->shuttingDown = true;
            st->input.resetAll();
            pushDiagnosticsAndExport(*st);
            break;

        default:
            break;
    }
}

void drainInputBuffers(EngineState& st) {
    android_input_buffer* buf = android_app_swap_input_buffers(st.app);
    if (!buf) return;

    for (uint64_t i = 0; i < buf->motionEventsCount; ++i) {
        st.input.onMotionEvent(buf->motionEvents[i]);
    }
    if (buf->motionEventsCount > 0) {
        android_app_clear_motion_events(buf);
    }

    for (uint64_t i = 0; i < buf->keyEventsCount; ++i) {
        st.input.onKeyEvent(buf->keyEvents[i]);
    }
    if (buf->keyEventsCount > 0) {
        android_app_clear_key_events(buf);
    }
}

std::vector<std::string> buildHudLines(const EngineState& st) {
    char fpsLine[64];
    std::snprintf(fpsLine, sizeof(fpsLine), "FPS: %.1f (%.1f MS)", st.fpsSmoothed, st.frameMsSmoothed);

    std::string gpuShort = st.renderer.gpuName();
    if (gpuShort.size() > 26) {
        gpuShort.resize(26);
    }

    return {
        "SCENE: " + st.scene.sceneName(),
        "ANIM: " + st.scene.animStatus(),
        fpsLine,
        "GPU: " + gpuShort,
    };
}

}  // namespace

void runAndroidApp(struct android_app* app) {
    EngineState st{};
    st.app = app;
    app->userData = &st;
    app->onAppCmd = handleAppCmd;
    android_app_set_motion_event_filter(app, motionEventFilter);
    android_app_set_key_event_filter(app, keyEventFilter);

    if (st.controls.loadFromAssets(app->activity->assetManager, "input/default_controls.json")) {
        st.input.configure(st.controls);
    } else {
        LOGW("Using built-in default input tuning (default_controls.json failed to load)");
    }

    auto prevTime = std::chrono::steady_clock::now();
    LOGI("Entering OpenWorldEngine M0 loop");

    while (!st.shuttingDown) {
        int events = 0;
        struct android_poll_source* source = nullptr;
        const int timeoutMs = (st.renderer.isReady() && st.hasFocus) ? 0 : 16;

        while (ALooper_pollOnce(timeoutMs, nullptr, &events, reinterpret_cast<void**>(&source)) >= 0) {
            if (source) {
                source->process(app, source);
            }
            if (app->destroyRequested != 0) {
                st.shuttingDown = true;
                break;
            }
        }
        if (st.shuttingDown) {
            break;
        }

        drainInputBuffers(st);

        const auto now = std::chrono::steady_clock::now();
        const float dt = std::clamp(std::chrono::duration<float>(now - prevTime).count(), 0.0005f, 0.1f);
        prevTime = now;

        const float instMs = dt * 1000.0f;
        const float instFps = 1.0f / dt;
        const float alpha = expSmoothAlpha(4.0f, dt);
        st.frameMsSmoothed += (instMs - st.frameMsSmoothed) * alpha;
        st.fpsSmoothed += (instFps - st.fpsSmoothed) * alpha;

        const ActionState actions = st.input.consumeFrameActions();
        st.camera.update(actions, dt);

        if (st.renderer.isReady()) {
            st.hudAccumSec += dt;
            const bool refreshHud = st.hudAccumSec >= 0.25;
            std::vector<std::string> hudLines;
            if (refreshHud) {
                st.hudAccumSec = 0.0;
                hudLines = buildHudLines(st);
            }
            st.renderer.drawFrame(st.camera.viewMatrix(), st.camera.position(), st.scene, hudLines, refreshHud);
        }
    }

    pushDiagnosticsAndExport(st);
    st.renderer.shutdown();
    LOGI("OpenWorldEngine M0 shutdown complete");
}

}  // namespace owe::platform

extern "C" void android_main(struct android_app* app) {
    owe::platform::runAndroidApp(app);
}
