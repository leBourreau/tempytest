#version 460 core

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;

layout(location = 0) out vec4 v_color;

layout(std140, push_constant) uniform Matrices
{
	mat4 worldViewProjMatrix;
};

void main()
{
	v_color = vec4(a_normal.rgb * 0.5 + 0.5, 1);
	gl_Position = worldViewProjMatrix * vec4(a_position, 1);
}
