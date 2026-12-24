// SPDX-License-Identifier: MPL-2.0
#include "platform/logger.hpp"

#include <android/log.h>

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <sstream>

namespace owe::platform {
namespace {
constexpr const char* kTag = "OpenWorldEngine";
std::mutex gLogMutex;

const char* thermalLabel(int code) {
    switch (code) {
        case 0: return "NONE";
        case 1: return "LIGHT";
        case 2: return "MODERATE";
        case 3: return "SEVERE";
        case 4: return "CRITICAL";
        case 5: return "EMERGENCY";
        case 6: return "SHUTDOWN";
        default: return "UNKNOWN";
    }
}
}  // namespace

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::appendLine(char level, const char* msg) {
    std::lock_guard<std::mutex> lock(gLogMutex);
    char formatted[1024];
    std::snprintf(formatted, sizeof(formatted), "[%c] %s", level, msg);
    mLines[mHead] = formatted;
    mHead = (mHead + 1) % kMaxLines;
    if (mCount < kMaxLines) {
        ++mCount;
    }
}

void Logger::info(const char* fmt, ...) {
    char buf[960];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    __android_log_print(ANDROID_LOG_INFO, kTag, "%s", buf);
    appendLine('I', buf);
}

void Logger::warn(const char* fmt, ...) {
    char buf[960];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    __android_log_print(ANDROID_LOG_WARN, kTag, "%s", buf);
    appendLine('W', buf);
}

void Logger::error(const char* fmt, ...) {
    char buf[960];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    __android_log_print(ANDROID_LOG_ERROR, kTag, "%s", buf);
    appendLine('E', buf);
}

void Logger::setDiagnostics(const RuntimeDiagnostics& diag) {
    std::lock_guard<std::mutex> lock(gLogMutex);
    mDiag = diag;
}

bool Logger::exportToDownloads(JavaVM* vm, jobject activity) {
    if (!vm || !activity) {
        return false;
    }

    std::string payload;
    {
        std::lock_guard<std::mutex> lock(gLogMutex);
        std::ostringstream oss;
        oss << "=== OpenWorldEngine Runtime Log ===\n";
        oss << "GPU: " << mDiag.gpuName << "\n";
        oss << "Vulkan: " << mDiag.vulkanVersion << "\n";
        oss << "SCENE: " << mDiag.activeScene << "\n";
        oss << "ANIM: " << mDiag.activeAnim << "\n";
        oss << "FPS: " << mDiag.fps << " (" << mDiag.frameTimeMs << " ms)\n";
        oss << "Thermal: " << thermalLabel(mDiag.thermalStatus)
            << " (" << mDiag.thermalStatus << ")\n";
        oss << "-----------------------------------\n";
        const size_t start = (mCount == kMaxLines) ? mHead : 0;
        for (size_t i = 0; i < mCount; ++i) {
            oss << mLines[(start + i) % kMaxLines] << "\n";
        }
        payload = oss.str();
    }

    JNIEnv* env = nullptr;
    bool didAttach = false;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
            return false;
        }
        didAttach = true;
    }

    bool ok = false;
    jclass cls = env->GetObjectClass(activity);
    if (cls) {
        jmethodID mid = env->GetMethodID(cls, "exportRuntimeLog", "(Ljava/lang/String;)Z");
        if (mid) {
            jstring jText = env->NewStringUTF(payload.c_str());
            if (jText) {
                ok = env->CallBooleanMethod(activity, mid, jText) == JNI_TRUE;
                env->DeleteLocalRef(jText);
            }
        }
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            ok = false;
        }
        env->DeleteLocalRef(cls);
    }

    if (didAttach) {
        vm->DetachCurrentThread();
    }
    return ok;
}

}  // namespace owe::platform
