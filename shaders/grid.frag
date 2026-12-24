#version 450

layout(push_constant) uniform ScenePush {
    mat4 viewProjPreRot;
    vec4 camPosSrgb;
    vec4 sunDirIntensity;
} pc;

layout(location = 0) in vec3 vWorldPos;
layout(location = 0) out vec4 outColor;

vec3 acesToneMap(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

float gridLine(vec2 coord, float scale, float thickness) {
    vec2 p = coord / scale;
    vec2 grid = abs(fract(p - 0.5) - 0.5) / max(fwidth(p), vec2(1e-4));
    float line = min(grid.x, grid.y);
    return 1.0 - min(line / thickness, 1.0);
}

void main() {
    vec2 xz = vWorldPos.xz;
    float dist = length(vWorldPos.xz - pc.camPosSrgb.xz);
    float fade = 1.0 - smoothstep(28.0, 118.0, dist);

    // Asphalt-concrete testbed surface lit subtly by warm sun + sky fill.
    vec3 baseCol = vec3(0.11, 0.125, 0.145);
    float checker = mod(floor(xz.x * 0.2) + floor(xz.y * 0.2), 2.0);
    baseCol += vec3(0.012) * checker;

    float minor = gridLine(xz, 1.0, 1.15) * (1.0 - smoothstep(14.0, 52.0, dist));
    float major = gridLine(xz, 5.0, 1.45);

    vec3 col = baseCol;
    col = mix(col, vec3(0.24, 0.30, 0.37), minor * 0.55);
    col = mix(col, vec3(0.55, 0.62, 0.70), major * 0.75);

    // Axis reference strips (X = warm coral-red, Z = coastal cyan-blue).
    vec2 fw = max(fwidth(xz), vec2(1e-4));
    float axisX = 1.0 - min(abs(xz.y) / (fw.y * 1.8), 1.0);
    float axisZ = 1.0 - min(abs(xz.x) / (fw.x * 1.8), 1.0);
    col = mix(col, vec3(0.95, 0.32, 0.28), axisX * 0.9);
    col = mix(col, vec3(0.18, 0.68, 0.98), axisZ * 0.9);

    vec3 sunDir = normalize(pc.sunDirIntensity.xyz);
    float sunWrap = max(sunDir.y, 0.0) * 0.6 + 0.4;
    col *= sunWrap * 1.15;

    // Horizon blend toward the golden-hour coastal sky haze.
    vec3 horizonFog = vec3(0.92, 0.58, 0.42);
    col = mix(horizonFog, col, fade);

    vec3 mapped = acesToneMap(col);
    if (pc.camPosSrgb.w > 0.5) {
        mapped = pow(mapped, vec3(1.0 / 2.2));
    }
    outColor = vec4(mapped, 1.0);
}
