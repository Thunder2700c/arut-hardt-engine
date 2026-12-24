#version 450

layout(push_constant) uniform SkyPush {
    mat4 invViewProjPreRot;
    vec4 sunDirIntensity;
    vec4 camPosSrgb;
} pc;

layout(location = 0) out vec2 vClipPos;

void main() {
    // Fullscreen triangle covering [-1, 1] NDC with zero vertex buffers.
    vec2 positions[3] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    vec2 pos = positions[gl_VertexIndex];
    vClipPos = pos;
    gl_Position = vec4(pos, 1.0, 1.0);
}
