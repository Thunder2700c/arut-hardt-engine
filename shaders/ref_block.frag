#version 450

layout(push_constant) uniform ScenePush {
    mat4 viewProjPreRot;
    vec4 camPosSrgb;
    vec4 sunDirIntensity;
} pc;

layout(location = 0) in vec3 vWorldPos;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec3 vColor;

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
    vec3 N = normalize(vNormal);
    vec3 V = normalize(pc.camPosSrgb.xyz - vWorldPos);
    vec3 L = normalize(pc.sunDirIntensity.xyz);
    vec3 H = normalize(V + L);

    float ndl = max(dot(N, L), 0.0);
    float ndh = max(dot(N, H), 0.0);
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 4.0);

    vec3 sunColor = vec3(1.0, 0.84, 0.64) * (1.8 * pc.sunDirIntensity.w);
    vec3 skyColor = vec3(0.32, 0.55, 0.85);
    vec3 groundBounce = vec3(0.28, 0.22, 0.20);

    // Hemisphere ambient approximates coastal HDR IBL prior to M1 cubemap pass.
    float hemi = N.y * 0.5 + 0.5;
    vec3 ambient = mix(groundBounce, skyColor, hemi) * 0.62;

    // Ground contact AO near Y = 0 keeps the architectural block grounded cleanly.
    float contactAo = mix(0.55, 1.0, smoothstep(0.0, 0.65, vWorldPos.y));

    vec3 diffuse = vColor * (ambient * contactAo + sunColor * ndl);
    vec3 spec = sunColor * pow(ndh, 48.0) * 0.28;
    vec3 rim = skyColor * fresnel * 0.35;

    float dist = length(vWorldPos - pc.camPosSrgb.xyz);
    float fogT = smoothstep(45.0, 125.0, dist);
    vec3 horizonFog = vec3(0.92, 0.58, 0.42);
    vec3 color = mix(diffuse + spec + rim, horizonFog, fogT);

    vec3 mapped = acesToneMap(color);
    if (pc.camPosSrgb.w > 0.5) {
        mapped = pow(mapped, vec3(1.0 / 2.2));
    }
    outColor = vec4(mapped, 1.0);
}
