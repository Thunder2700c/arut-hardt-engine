// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace owe {

constexpr float kPi = 3.14159265358979323846f;

inline float degToRad(float deg) {
    return deg * (kPi / 180.0f);
}

inline float expSmoothAlpha(float rate, float dt) {
    return 1.0f - std::exp(-std::max(0.0f, rate) * std::max(0.0f, dt));
}

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    float length() const { return std::sqrt(x * x + y * y); }
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
};

struct Vec4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
};

inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
    };
}

inline Vec3 normalize(const Vec3& v) {
    const float len = std::sqrt(dot(v, v));
    if (len < 1e-6f) {
        return {0.0f, 0.0f, 0.0f};
    }
    const float inv = 1.0f / len;
    return {v.x * inv, v.y * inv, v.z * inv};
}

// Column-major 4x4 matrix matching GLSL mat4.
struct Mat4 {
    float m[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };

    static Mat4 identity() { return Mat4{}; }

    static Mat4 rotateZ(float radians) {
        Mat4 r{};
        const float c = std::cos(radians);
        const float s = std::sin(radians);
        r.m[0] = c;
        r.m[1] = s;
        r.m[4] = -s;
        r.m[5] = c;
        return r;
    }

    static Mat4 preRotationMatrix(VkSurfaceTransformFlagBitsKHR transform) {
        switch (transform) {
            case VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR:
                return rotateZ(degToRad(90.0f));
            case VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR:
                return rotateZ(degToRad(180.0f));
            case VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR:
                return rotateZ(degToRad(270.0f));
            default:
                return identity();
        }
    }

    // Right-handed perspective with Vulkan [0, 1] depth and Y-flip for upright clip space.
    static Mat4 perspectiveVulkan(float fovYRadians, float aspect, float zNear, float zFar) {
        Mat4 p{};
        const float f = 1.0f / std::tan(fovYRadians * 0.5f);
        p.m[0] = f / std::max(aspect, 0.01f);
        p.m[5] = -f;
        p.m[10] = zFar / (zNear - zFar);
        p.m[11] = -1.0f;
        p.m[14] = (zFar * zNear) / (zNear - zFar);
        p.m[15] = 0.0f;
        return p;
    }

    static Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
        const Vec3 f = normalize(center - eye);
        const Vec3 s = normalize(cross(f, up));
        const Vec3 u = cross(s, f);
        Mat4 v{};
        v.m[0] = s.x;
        v.m[4] = s.y;
        v.m[8] = s.z;
        v.m[1] = u.x;
        v.m[5] = u.y;
        v.m[9] = u.z;
        v.m[2] = -f.x;
        v.m[6] = -f.y;
        v.m[10] = -f.z;
        v.m[12] = -dot(s, eye);
        v.m[13] = -dot(u, eye);
        v.m[14] = dot(f, eye);
        return v;
    }

    static Mat4 multiply(const Mat4& a, const Mat4& b) {
        Mat4 out{};
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += a.m[k * 4 + row] * b.m[col * 4 + k];
                }
                out.m[col * 4 + row] = sum;
            }
        }
        return out;
    }

    // Gauss-Jordan 4x4 matrix inverse (safe fallback to identity if singular).
    static Mat4 inverse(const Mat4& src) {
        float aug[4][8]{};
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                aug[row][col] = src.m[col * 4 + row];
                aug[row][col + 4] = (row == col) ? 1.0f : 0.0f;
            }
        }
        for (int i = 0; i < 4; ++i) {
            int pivotRow = i;
            float pivotAbs = std::fabs(aug[i][i]);
            for (int r = i + 1; r < 4; ++r) {
                const float val = std::fabs(aug[r][i]);
                if (val > pivotAbs) {
                    pivotAbs = val;
                    pivotRow = r;
                }
            }
            if (pivotAbs < 1e-8f) {
                return identity();
            }
            if (pivotRow != i) {
                for (int c = 0; c < 8; ++c) {
                    std::swap(aug[i][c], aug[pivotRow][c]);
                }
            }
            const float invPivot = 1.0f / aug[i][i];
            for (int c = 0; c < 8; ++c) {
                aug[i][c] *= invPivot;
            }
            for (int r = 0; r < 4; ++r) {
                if (r == i) {
                    continue;
                }
                const float factor = aug[r][i];
                for (int c = 0; c < 8; ++c) {
                    aug[r][c] -= factor * aug[i][c];
                }
            }
        }
        Mat4 out{};
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                out.m[col * 4 + row] = aug[row][col + 4];
            }
        }
        return out;
    }
};

}  // namespace owe
