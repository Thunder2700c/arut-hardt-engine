// SPDX-License-Identifier: MPL-2.0
#include "platform/control_scheme.hpp"
#include "platform/logger.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace owe::platform {
namespace {

// Minimal dependency-free, exception-free JSON parser for control schemas.
class JsonCursor {
public:
    explicit JsonCursor(const std::string& src) : mSrc(src) {}

    void skipWs() {
        while (mPos < mSrc.size() && std::isspace(static_cast<unsigned char>(mSrc[mPos]))) {
            ++mPos;
        }
    }

    bool consume(char ch) {
        skipWs();
        if (mPos < mSrc.size() && mSrc[mPos] == ch) {
            ++mPos;
            return true;
        }
        return false;
    }

    char peek() {
        skipWs();
        return mPos < mSrc.size() ? mSrc[mPos] : '\0';
    }

    bool parseString(std::string& out) {
        skipWs();
        if (mPos >= mSrc.size() || mSrc[mPos] != '"') {
            return false;
        }
        ++mPos;
        out.clear();
        while (mPos < mSrc.size()) {
            const char c = mSrc[mPos++];
            if (c == '"') {
                return true;
            }
            if (c == '\\' && mPos < mSrc.size()) {
                out.push_back(mSrc[mPos++]);
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    bool parseNumber(float& out) {
        skipWs();
        const char* start = mSrc.c_str() + mPos;
        char* end = nullptr;
        out = std::strtof(start, &end);
        if (end == start) {
            return false;
        }
        mPos = static_cast<size_t>(end - mSrc.c_str());
        return true;
    }

    bool parseBool(bool& out) {
        skipWs();
        if (mSrc.compare(mPos, 4, "true") == 0) {
            mPos += 4;
            out = true;
            return true;
        }
        if (mSrc.compare(mPos, 5, "false") == 0) {
            mPos += 5;
            out = false;
            return true;
        }
        return false;
    }

    bool skipValue() {
        const char c = peek();
        if (c == '"') {
            std::string tmp;
            return parseString(tmp);
        }
        if (c == '{') {
            ++mPos;
            if (consume('}')) {
                return true;
            }
            while (mPos < mSrc.size()) {
                std::string k;
                if (!parseString(k) || !consume(':') || !skipValue()) {
                    return false;
                }
                if (consume('}')) {
                    return true;
                }
                if (!consume(',')) {
                    return false;
                }
            }
            return false;
        }
        if (c == '[') {
            ++mPos;
            if (consume(']')) {
                return true;
            }
            while (mPos < mSrc.size()) {
                if (!skipValue()) {
                    return false;
                }
                if (consume(']')) {
                    return true;
                }
                if (!consume(',')) {
                    return false;
                }
            }
            return false;
        }
        if (c == 't' || c == 'f') {
            bool b = false;
            return parseBool(b);
        }
        if (mSrc.compare(mPos, 4, "null") == 0) {
            mPos += 4;
            return true;
        }
        float num = 0.0f;
        return parseNumber(num);
    }

private:
    const std::string& mSrc;
    size_t mPos = 0;
};

bool parseTuningObject(JsonCursor& cur, ControlTuning& tuning) {
    if (!cur.consume('{')) {
        return false;
    }
    if (cur.consume('}')) {
        return true;
    }
    for (;;) {
        std::string key;
        if (!cur.parseString(key) || !cur.consume(':')) {
            return false;
        }
        if (key == "stick_mode") {
            std::string mode;
            if (!cur.parseString(mode)) return false;
            tuning.floatingStick = (mode == "floating");
        } else if (key == "stick_deadzone") {
            if (!cur.parseNumber(tuning.stickDeadzone)) return false;
        } else if (key == "sprint_lock_threshold") {
            if (!cur.parseNumber(tuning.sprintLockThreshold)) return false;
        } else if (key == "look_sensitivity_x") {
            if (!cur.parseNumber(tuning.lookSensitivityX)) return false;
        } else if (key == "look_sensitivity_y") {
            if (!cur.parseNumber(tuning.lookSensitivityY)) return false;
        } else if (key == "look_acceleration") {
            if (!cur.parseNumber(tuning.lookAcceleration)) return false;
        } else if (key == "auto_hide_touch_on_gamepad") {
            if (!cur.parseBool(tuning.autoHideTouchOnGamepad)) return false;
        } else {
            if (!cur.skipValue()) return false;
        }
        if (cur.consume('}')) return true;
        if (!cur.consume(',')) return false;
    }
}

bool parseWidgetObject(JsonCursor& cur, WidgetLayout& w) {
    if (!cur.consume('{')) return false;
    if (cur.consume('}')) return true;
    for (;;) {
        std::string key;
        if (!cur.parseString(key) || !cur.consume(':')) return false;
        if (key == "id") {
            if (!cur.parseString(w.id)) return false;
        } else if (key == "type") {
            if (!cur.parseString(w.type)) return false;
        } else if (key == "action") {
            if (!cur.parseString(w.action)) return false;
        } else if (key == "label") {
            if (!cur.parseString(w.label)) return false;
        } else if (key == "x") {
            if (!cur.parseNumber(w.x)) return false;
        } else if (key == "y") {
            if (!cur.parseNumber(w.y)) return false;
        } else if (key == "w") {
            if (!cur.parseNumber(w.w)) return false;
        } else if (key == "h") {
            if (!cur.parseNumber(w.h)) return false;
        } else if (key == "size") {
            if (!cur.parseNumber(w.size)) return false;
        } else if (key == "opacity") {
            if (!cur.parseNumber(w.opacity)) return false;
        } else if (key == "visible_only_near_target") {
            if (!cur.parseBool(w.visibleOnlyNearTarget)) return false;
        } else if (key == "customizable") {
            if (!cur.parseBool(w.customizable)) return false;
        } else {
            if (!cur.skipValue()) return false;
        }
        if (cur.consume('}')) return true;
        if (!cur.consume(',')) return false;
    }
}

bool parseLayerObject(JsonCursor& cur, ControlLayer& layer) {
    if (!cur.consume('{')) return false;
    if (cur.consume('}')) return true;
    for (;;) {
        std::string key;
        if (!cur.parseString(key) || !cur.consume(':')) return false;
        if (key == "widgets") {
            if (!cur.consume('[')) return false;
            if (!cur.consume(']')) {
                for (;;) {
                    WidgetLayout w{};
                    if (!parseWidgetObject(cur, w)) return false;
                    layer.widgets.push_back(std::move(w));
                    if (cur.consume(']')) break;
                    if (!cur.consume(',')) return false;
                }
            }
        } else {
            if (!cur.skipValue()) return false;
        }
        if (cur.consume('}')) return true;
        if (!cur.consume(',')) return false;
    }
}

}  // namespace

bool ControlScheme::loadFromAssets(AAssetManager* mgr, const char* path) {
    if (!mgr || !path) {
        return false;
    }
    AAsset* asset = AAssetManager_open(mgr, path, AASSET_MODE_BUFFER);
    if (!asset) {
        LOGE("ControlScheme: failed to open asset '%s'", path);
        return false;
    }
    const off_t length = AAsset_getLength(asset);
    std::string text;
    if (length > 0) {
        text.resize(static_cast<size_t>(length));
        const int readBytes = AAsset_read(asset, text.data(), static_cast<size_t>(length));
        if (readBytes <= 0) {
            AAsset_close(asset);
            LOGE("ControlScheme: failed to read asset '%s'", path);
            return false;
        }
        text.resize(static_cast<size_t>(readBytes));
    }
    AAsset_close(asset);

    JsonCursor cur(text);
    if (!cur.consume('{')) {
        LOGE("ControlScheme: malformed JSON root in '%s'", path);
        return false;
    }
    onFoot = ControlLayer{"OnFoot", {}};
    inVehicle = ControlLayer{"InVehicle", {}};

    if (!cur.consume('}')) {
        for (;;) {
            std::string key;
            if (!cur.parseString(key) || !cur.consume(':')) {
                LOGE("ControlScheme: parse error near top-level key");
                return false;
            }
            if (key == "schema_version") {
                float v = 1.0f;
                if (!cur.parseNumber(v)) return false;
                schemaVersion = static_cast<int>(v);
            } else if (key == "profile_name") {
                if (!cur.parseString(profileName)) return false;
            } else if (key == "tuning") {
                if (!parseTuningObject(cur, tuning)) return false;
            } else if (key == "layers") {
                if (!cur.consume('{')) return false;
                if (!cur.consume('}')) {
                    for (;;) {
                        std::string layerKey;
                        if (!cur.parseString(layerKey) || !cur.consume(':')) return false;
                        if (layerKey == "OnFoot") {
                            if (!parseLayerObject(cur, onFoot)) return false;
                        } else if (layerKey == "InVehicle") {
                            if (!parseLayerObject(cur, inVehicle)) return false;
                        } else {
                            if (!cur.skipValue()) return false;
                        }
                        if (cur.consume('}')) break;
                        if (!cur.consume(',')) return false;
                    }
                }
            } else {
                if (!cur.skipValue()) return false;
            }
            if (cur.consume('}')) break;
            if (!cur.consume(',')) return false;
        }
    }

    tuning.stickDeadzone = std::clamp(tuning.stickDeadzone, 0.0f, 0.95f);
    LOGI(
        "ControlScheme loaded profile='%s' v%d onFoot=%zu inVehicle=%zu deadzone=%.2f",
        profileName.c_str(), schemaVersion, onFoot.widgets.size(), inVehicle.widgets.size(),
        tuning.stickDeadzone
    );
    return true;
}

const WidgetLayout* ControlScheme::findWidget(
    const std::string& layerName,
    const std::string& action
) const {
    const ControlLayer* layer = (layerName == "InVehicle") ? &inVehicle : &onFoot;
    for (const auto& w : layer->widgets) {
        if (w.action == action) {
            return &w;
        }
    }
    return nullptr;
}

}  // namespace owe::platform
