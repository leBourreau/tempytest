#pragma once
#include <glm/glm.hpp>
#include <string>
#include <tiny_gltf_v3.h>
#include <vector>

#include "Vertex.hpp"
#include <iostream>

static bool LoadGLTFModel(const std::string& filepath,
						  std::vector<Vertex>& outVertices,
						  std::vector<uint32_t>& outIndices)
{
	tg3_model model;
	tg3_error_stack errors;
	tg3_parse_options opts;

	tg3_parse_options_init(&opts);
	tg3_error_stack_init(&errors);

	tg3_error_code err = tg3_parse_file(&model, &errors, filepath.c_str(), static_cast<uint32_t>(filepath.size()), &opts);

	if(err != tg3_error_code::TG3_OK)
	{
		for(uint32_t i = 0; i < errors.count; ++i)
		{
			fprintf(stderr, "[%d] %s\n", (int)errors.entries[i].severity,
					errors.entries[i].message ? errors.entries[i].message : "(null)");
		}
		tg3_error_stack_free(&errors);
		return false;
	}
	tg3_error_stack_free(&errors);

	auto get_accessor_data = [&](int32_t accessor_index, const uint8_t*& outDataPtr, size_t& outCount, int32_t& outComponentType, int32_t& outType)
	{
		if(accessor_index < 0 || static_cast<uint32_t>(accessor_index) >= model.accessors_count) return false;
		const auto& acc = model.accessors[accessor_index];
		outCount = acc.count;
		outComponentType = acc.component_type;
		outType = acc.type;

		if(acc.buffer_view < 0 || static_cast<uint32_t>(acc.buffer_view) >= model.buffer_views_count) return false;
		const auto& bv = model.buffer_views[acc.buffer_view];

		if(bv.buffer < 0 || static_cast<uint32_t>(bv.buffer) >= model.buffers_count) return false;
		const auto& buf = model.buffers[bv.buffer];

		outDataPtr = buf.data.data + bv.byte_offset + acc.byte_offset;
		return true;
	};

	/*std::cout << "materials_count: " << model.materials_count << std::endl;
	std::cout << "textures_count: " << model.textures_count << std::endl;
	std::cout << "images_count: " << model.images_count << std::endl;
	std::cout << "skins_count: " << model.skins_count << std::endl;
	std::cout << "samplers_count: " << model.samplers_count << std::endl;
	std::cout << "scenes_count: " << model.scenes_count << std::endl;
	std::cout << "meshes_count: " << model.meshes_count << std::endl;*/

	for(size_t m = 0; m < model.meshes_count; ++m)
	{
		const auto& mesh = model.meshes[m];
		for(size_t p = 0; p < mesh.primitives_count; ++p)
		{
			const auto& primitive = mesh.primitives[p];

			const uint8_t* positionPtr = nullptr;
			const uint8_t* normalPtr = nullptr;
			const uint8_t* texCoordPtr = nullptr;
			const uint8_t* tangentPtr = nullptr;
			size_t vertexCount = 0;
			int32_t dummyComp, dummyType;
			int32_t texCoordCompType, texCoordType;

			if(primitive.attributes_count > 0)
			{
				for(size_t a = 0; a < primitive.attributes_count; ++a)
				{
					const auto& attr = primitive.attributes[a];
					std::cout << "Attribute: " << (attr.key.data ? attr.key.data : "(null)") << ", accessor index: " << attr.value << std::endl;
					if(attr.key.data && std::string(attr.key.data) == "POSITION")
					{
						get_accessor_data(attr.value, positionPtr, vertexCount, dummyComp, dummyType);
						continue;
					}
					else if(attr.key.data && std::string(attr.key.data) == "NORMAL")
					{
						size_t nVerts;
						get_accessor_data(attr.value, normalPtr, nVerts, dummyComp, dummyType);
						continue;
					}
					else if(attr.key.data && std::string(attr.key.data) == "TEXCOORD_0")
					{
						size_t uVert;
						get_accessor_data(attr.value, texCoordPtr, uVert, texCoordCompType, texCoordType);
						continue;
					}
					else if(attr.key.data && std::string(attr.key.data) == "TANGENT")
					{
						size_t tVert;
						get_accessor_data(attr.value, tangentPtr, tVert, dummyComp, dummyType);
						continue;
					}
				}
			}

			size_t baseVertexIndex = outVertices.size();
			outVertices.resize(baseVertexIndex + vertexCount);

			const float* positions = reinterpret_cast<const float*>(positionPtr);
			const float* normals = reinterpret_cast<const float*>(normalPtr);
			const float* texCoords = reinterpret_cast<const float*>(texCoordPtr);
			const float* tangents = reinterpret_cast<const float*>(tangentPtr);

			for(size_t i = 0; i < vertexCount; ++i)
			{
				Vertex& v = outVertices[baseVertexIndex + i];
				if(positions)
				{
					v.position = glm::vec3(positions[i * 3 + 0],
										   positions[i * 3 + 1],
										   positions[i * 3 + 2]);
				}
				if(normals)
				{
					v.normal = glm::vec3(normals[i * 3 + 0],
										 normals[i * 3 + 1],
										 normals[i * 3 + 2]);
				}
				else { v.normal = glm::vec3(0.0f, 1.0f, 0.0f); }
				if(texCoords)
				{
					v.texCoords = glm::vec2(texCoords[i * 2 + 0],
											texCoords[i * 2 + 1]);
				}
				else { v.texCoords = glm::vec2(0.0f); }
				if(tangents)
				{
					v.tangent = glm::vec4(tangents[i * 4 + 0],
										  tangents[i * 4 + 1],
										  tangents[i * 4 + 2],
										  tangents[i * 4 + 3]);
				}
				else { v.tangent = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f); }
			}

			if(primitive.indices >= 0)
			{
				const uint8_t* indexPtr = nullptr;
				size_t indexCount = 0;
				int32_t componentType, indexType;

				if(get_accessor_data(primitive.indices, indexPtr, indexCount, componentType, indexType))
				{
					for(size_t i = 0; i < indexCount; ++i)
					{
						uint32_t index = 0;
						if(componentType == TG3_COMPONENT_TYPE_UNSIGNED_BYTE)
						{
							index = reinterpret_cast<const uint8_t*>(indexPtr)[i];
						}
						else if(componentType == TG3_COMPONENT_TYPE_UNSIGNED_SHORT)
						{
							index = reinterpret_cast<const uint16_t*>(indexPtr)[i];
						}
						else if(componentType == TG3_COMPONENT_TYPE_UNSIGNED_INT)
						{
							index = reinterpret_cast<const uint32_t*>(indexPtr)[i];
						}
						outIndices.push_back(index + static_cast<uint32_t>(baseVertexIndex));
					}
				}
			}
		}
	}

	tg3_model_free(&model);
	return true;
}