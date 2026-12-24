// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <jni.h>
#include <cstdint>
#include <string>

namespace owe::platform {

struct RuntimeDiagnostics {
    std::string gpuName = "Unknown";
    std::string vulkanVersion = "Unknown";
    std::string activeScene = "M0_COASTAL_GRID";
    std::string activeAnim = "NONE (M0_STATIC)";
    float fps = 0.0f;
    float frameTimeMs = 0.0f;
    int thermalStatus = -1;
};

class Logger {
public:
    static Logger& instance();

    void info(const char* fmt, ...);
    void warn(const char* fmt, ...);
    void error(const char* fmt, ...);

    void setDiagnostics(const RuntimeDiagnostics& diag);
    bool exportToDownloads(JavaVM* vm, jobject activity);

private:
    Logger() = default;
    void appendLine(char level, const char* msg);

    static constexpr size_t kMaxLines = 512;
    std::string mLines[kMaxLines];
    size_t mHead = 0;
    size_t mCount = 0;
    RuntimeDiagnostics mDiag{};
};

#define LOGI(...) ::owe::platform::Logger::instance().info(__VA_ARGS__)
#define LOGW(...) ::owe::platform::Logger::instance().warn(__VA_ARGS__)
#define LOGE(...) ::owe::platform::Logger::instance().error(__VA_ARGS__)

}  // namespace owe::platform
