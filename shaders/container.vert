#version 460 core
layout(location = 0) in vec2 a_position;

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
    gl_Position = vec4(2.0 * a_position / textData.viewportSize - 1.0, 0.0, 1.0);
	gl_Position.y*=-1;
}