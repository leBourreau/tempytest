#version 460 core
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec2 a_uv;
layout(location = 0) out vec2 o_uv;

layout(push_constant) uniform TextConstants
{
	vec2 viewportSize;
	float screenPxRange;
	float padding;
	vec4 color;
} textData;

void main()
{
	o_uv = a_uv;
	gl_Position = vec4(2.0 * a_position / textData.viewportSize - 1.0, 0.0, 1.0);
	gl_Position.y*=-1;
}