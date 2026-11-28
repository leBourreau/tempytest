#version 460 core

layout(location = 0) out vec3 v_viewDir;

layout(std140, push_constant) uniform PushConstants {
    mat4 invViewProj;
} cam;

const vec2 positions[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

void main()
{
    vec2 pos = positions[gl_VertexIndex];
    vec4 ndcPos = vec4(pos, 0.0, 1.0);

    vec4 worldPos = cam.invViewProj * ndcPos;
    worldPos /= worldPos.w;

    v_viewDir = normalize(worldPos.xyz);

    gl_Position = ndcPos;
}
