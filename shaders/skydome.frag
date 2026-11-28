#version 460 core

layout(location = 0) in vec3 v_viewDir;
layout(location = 0) out vec4 o_color;

layout(set = 0, binding = 0) uniform sampler2D u_skyTexture;

const float PI = 3.14159265359;

void main()
{
	vec3 dir = normalize(v_viewDir);

	float u = atan(dir.z, dir.x) / (2.0 * PI) + 0.25;
	float v = acos(clamp(dir.y,-1,1)) / PI;

	o_color = texture(u_skyTexture, vec2(u, v));
}
