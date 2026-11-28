#version 460 core

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_texCoords;
layout(location = 3) in vec4 a_tangent;

layout(location = 0) out vec2 v_UV;

layout(location = 1) out VTF{
	vec3 L;
	vec3 V;
	vec3 N;

	vec3 T;
	vec3 B;
} vtf;

layout(std140, push_constant) uniform PushConstants{
	mat4 worldMatrix;
	float uvScale;
	uint textureIndex;
	uint normalIndex;
}pc;

layout(set = 0, binding = 0) uniform GlobalUBO
{
	mat4 viewMatrix;
	mat4 projMatrix;
	vec4 pos_cam;
	vec4 dir_light;
};

void main()
{
    vtf.T = a_tangent.xyz;
	vtf.N = a_normal;
	vtf.B = cross(vtf.N, vtf.T);

	vtf.L = -dir_light.xyz; // vecteur direction lumière (point vers lumière)
	vtf.V = pos_cam.xyz - a_position; // vecteur du point vers la caméra

	v_UV = a_texCoords;
	if(pc.uvScale!=0)
		v_UV *= pc.uvScale;

	mat4 worldViewProjMatrix = projMatrix * viewMatrix * pc.worldMatrix;

	gl_Position = worldViewProjMatrix * vec4(a_position, 1);
}
