// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <android/asset_manager.h>

#include <string>
#include <vector>

namespace owe::platform {

struct ControlTuning {
    bool floatingStick = true;
    float stickDeadzone = 0.12f;
    float sprintLockThreshold = 1.25f;
    float lookSensitivityX = 0.22f;
    float lookSensitivityY = 0.18f;
    float lookAcceleration = 1.15f;
    bool autoHideTouchOnGamepad = true;
};

struct WidgetLayout {
    std::string id;
    std::string type;
    std::string action;
    std::string label;
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    float size = 0.08f;
    float opacity = 0.7f;
    bool visibleOnlyNearTarget = false;
    bool customizable = true;
};

struct ControlLayer {
    std::string name;
    std::vector<WidgetLayout> widgets;
};

struct ControlScheme {
    int schemaVersion = 1;
    std::string profileName = "Default";
    ControlTuning tuning{};
    ControlLayer onFoot{};
    ControlLayer inVehicle{};

    bool loadFromAssets(AAssetManager* mgr, const char* path);
    const WidgetLayout* findWidget(const std::string& layerName, const std::string& action) const;
};

}  // namespace owe::platform
