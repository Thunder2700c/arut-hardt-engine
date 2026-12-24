#version 450

layout(push_constant) uniform SkyPush {
    mat4 invViewProjPreRot;
    vec4 sunDirIntensity;
    vec4 camPosSrgb;
} pc;

layout(location = 0) in vec2 vClipPos;
layout(location = 0) out vec4 outColor;

vec3 acesToneMap(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec4 worldFar = pc.invViewProjPreRot * vec4(vClipPos, 1.0, 1.0);
    vec3 rayDir = normalize(worldFar.xyz / max(worldFar.w, 1e-4) - pc.camPosSrgb.xyz);
    vec3 sunDir = normalize(pc.sunDirIntensity.xyz);

    float elev = clamp(rayDir.y, -0.25, 1.0);
    float upT = clamp(elev, 0.0, 1.0);

    // Coastal golden-hour sky palette (deep ocean azure -> tropical cyan -> warm peach horizon).
    vec3 zenithCol = vec3(0.06, 0.18, 0.48);
    vec3 midSkyCol = vec3(0.20, 0.52, 0.80);
    vec3 horizonCol = vec3(1.15, 0.68, 0.44);
    vec3 groundHaze = vec3(0.16, 0.17, 0.21);

    vec3 sky = mix(horizonCol, midSkyCol, smoothstep(0.0, 0.28, upT));
    sky = mix(sky, zenithCol, smoothstep(0.20, 0.90, upT));
    if (rayDir.y < 0.0) {
        sky = mix(horizonCol * 0.65, groundHaze, smoothstep(0.0, -0.18, rayDir.y));
    }

    // Subtle atmospheric sun scatter + crisp solar disk.
    float cosTheta = max(dot(rayDir, sunDir), 0.0);
    float mieGlow = pow(cosTheta, 8.0) * 0.45 + pow(cosTheta, 64.0) * 1.15;
    float sunDisk = smoothstep(0.9990, 0.9997, cosTheta) * 12.0;
    vec3 sunTint = vec3(1.0, 0.82, 0.58) * pc.sunDirIntensity.w;
    sky += sunTint * (mieGlow + sunDisk);

    // Gentle pink-coral horizon band inspired by humid coastal dusk.
    float coastalBand = exp(-abs(rayDir.y - 0.04) * 16.0) * (0.25 + 0.75 * pow(cosTheta, 2.0));
    sky += vec3(0.95, 0.40, 0.48) * coastalBand * 0.22;

    vec3 mapped = acesToneMap(sky);
    if (pc.camPosSrgb.w > 0.5) {
        mapped = pow(mapped, vec3(1.0 / 2.2));
    }
    outColor = vec4(mapped, 1.0);
}
