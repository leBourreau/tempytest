#version 460 core

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform TextConstants
{
    vec2 viewportSize;
    vec2 position;
    vec2 size; 
    float radius;
    vec4 color;
} textData;



void main()
{
    
    vec2 p = gl_FragCoord.xy - textData.position;
    float r = min(textData.radius, min(textData.size.x, textData.size.y) * 0.5);
    vec2 q = abs(p) - textData.size *0.5 + vec2(r);

    float distance = length(max(q, 0.0))+ min(max(q.x, q.y), 0.0) - r;

    if (distance > 0.0)
        discard;

    outColor = textData.color;
}