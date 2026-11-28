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
	vec4 ambient;
	vec4 diffuse;
	vec4 specular;
	float shininess;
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

mat3 getNormalMatrix()
{
	return transpose(inverse(mat3(pc.worldMatrix)));
}

void main()
{
	vec3 L_unit = normalize(vtf.L);
	vec3 V_unit = normalize(vtf.V);
	vec3 N_unit = normalize(vtf.N);

//	vec4 T1 = (material.hasTexture !=0) ? texture(diffuseTex, UV) : material.diffuse;
	vec4 T1 = (material.hasTexture !=0) ? texture(globalTextures[nonuniformEXT(pc.textureIndex)], UV) : vec4(1.0,0.0,1.0,1);

	vec4 v_color = T1;

	if(material.hasNormals != 0)
		N_unit = getNormalFromMap();

	mat3 normalMat = getNormalMatrix();
	N_unit = normalize(normalMat * N_unit);

	float I_Diff = 0.75f * max(dot(N_unit, L_unit),0);
//	float I_Diff = material.diffuse.a * max(dot(N_unit, L_unit),0);

	vec3 R = reflect(-L_unit,N_unit);
	float I_Spec = 0.45f * pow(max(dot(R,V_unit),0),16);
//	float I_Spec = material.specular.a * pow(max(dot(R,V_unit),0),material.shininess);

//	float factor = 0.0;
//	vec4 v_color = mix(
//		T1,
//		T2,
//		factor
//	);
//	vec4 v_color = vec4(vec3(factor),1);

//	vec3 C_f = material.ambient.a * material.ambient.rgb + (I_Diff * v_color.rgb + I_Spec) * material.diffuse.rgb;
	vec3 C_f = 0.2 * v_color.rgb + (I_Diff * v_color.rgb + I_Spec) * vec3(1.0,1.0,1.0);

	o_color = vec4(C_f, v_color.a);
}
