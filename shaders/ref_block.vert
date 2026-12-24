#version 450

layout(push_constant) uniform ScenePush {
    mat4 viewProjPreRot;
    vec4 camPosSrgb;
    vec4 sunDirIntensity;
} pc;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inColor;

layout(location = 0) out vec3 vWorldPos;
layout(location = 1) out vec3 vNormal;
layout(location = 2) out vec3 vColor;

void main() {
    vWorldPos = inPos;
    vNormal = inNormal;
    vColor = inColor;
    gl_Position = pc.viewProjPreRot * vec4(inPos, 1.0);
}
