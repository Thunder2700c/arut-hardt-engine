#version 450

layout(push_constant) uniform ScenePush {
    mat4 viewProjPreRot;
    vec4 camPosSrgb;
    vec4 sunDirIntensity;
} pc;

layout(location = 0) out vec3 vWorldPos;

void main() {
    // Large flat ground quad at Y = 0 generated without vertex buffers.
    const float extent = 140.0;
    vec2 corners[6] = vec2[](
        vec2(-extent, -extent),
        vec2( extent, -extent),
        vec2( extent,  extent),
        vec2(-extent, -extent),
        vec2( extent,  extent),
        vec2(-extent,  extent)
    );
    vec2 xz = corners[gl_VertexIndex];
    vWorldPos = vec3(xz.x, 0.0, xz.y);
    gl_Position = pc.viewProjPreRot * vec4(vWorldPos, 1.0);
}
