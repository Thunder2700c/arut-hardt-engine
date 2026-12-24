#version 450

layout(push_constant) uniform HudPush {
    mat4 preRotation;
} pc;

layout(location = 0) in vec2 inPos;
layout(location = 1) in vec4 inColor;

layout(location = 0) out vec4 vColor;

void main() {
    vColor = inColor;
    gl_Position = pc.preRotation * vec4(inPos, 0.0, 1.0);
}
