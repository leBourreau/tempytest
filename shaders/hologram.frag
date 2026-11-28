#version 460 core
#extension GL_EXT_nonuniform_qualifier : require

layout(location = 0) in vec2 UV;
layout(location = 1) in VTF{
	vec3 L;
	vec3 V;
	vec3 N;

	vec3 T;
	vec3 B;
} vtf;
layout(location = 0) out vec4 o_color;

layout(set = 1, binding = 0) uniform sampler2D globalTextures[];

layout(set = 2, binding = 0) uniform MaterialBlock {
	vec4 diffuse;
	uint hasTexture;
	uint hasNormals;
} material;

layout(std140, push_constant) uniform PushConstants{
	mat4 worldMatrix;
	float uvScale;
	uint textureIndex;
	uint normalIndex;
}pc;

vec3 getNormalFromMap()
{
	vec3 T = normalize(vtf.T);
	vec3 B = normalize(vtf.B);
	vec3 N = normalize(vtf.N);

	mat3 TBN = mat3(T, B, N);

	vec3 normalSample = texture(globalTextures[nonuniformEXT(pc.normalIndex)], UV).rgb;
	normalSample = normalSample * 2.0 - 1.0;
	vec3 objectNormal = normalize(TBN * normalSample);
	return objectNormal;
}

void main()
{
	vec3 L_unit = normalize(vtf.L);
	vec3 V_unit = normalize(vtf.V);
	vec3 N_unit = normalize(vtf.N);

	vec4 T1 = (material.hasTexture !=0) ? texture(globalTextures[nonuniformEXT(pc.textureIndex)], UV) : material.diffuse;

	vec4 v_color = T1;

	if(material.hasNormals != 0)
		N_unit = getNormalFromMap();

	o_color = v_color;
}