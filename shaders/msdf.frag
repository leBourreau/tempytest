#version 460 core
layout(location = 0) in vec2 a_uv;
layout(location = 0) out vec4 outFragColor;
layout(set = 0, binding = 0) uniform sampler2D u_AtlasTexture;
layout(push_constant) uniform TextConstants
{
    vec2 viewportSize;
    float screenPxRange;
    float padding;
    vec4 color;
} textData;

float median(float r, float g, float b)
{
    return max(min(r, g), min(max(r, g), b));
}

void main()
{
    vec3 msd = texture(u_AtlasTexture, a_uv).rgb;
    float sd = median(msd.r, msd.g, msd.b);
    float screenPxDistance = textData.screenPxRange * (sd - 0.5);
    float opacity = clamp(screenPxDistance + 0.5, 0.0, 1.0);
    outFragColor = vec4(textData.color.rgb, textData.color.a * opacity);
}