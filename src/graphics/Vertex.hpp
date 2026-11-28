#pragma once
#include <glm/glm.hpp>
#include <graphics/VulkanDef.h>

enum VERTEX_ATTRIBUTE
{
	POSITION,
	NORMAL,
	UV,
	TANGENT,
};

struct Vertex
{
	glm::vec3 position;
	glm::vec3 normal{0, 1, 0};
	glm::vec2 texCoords{0, 0};
	glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};

	static vk::VertexInputBindingDescription GetBindingDescription()
	{
		return vk::VertexInputBindingDescription{0, sizeof(Vertex), vk::VertexInputRate::eVertex};
	}
	static std::vector<vk::VertexInputAttributeDescription> GetAttributeDescriptions()
	{
		std::vector<vk::VertexInputAttributeDescription> attributes(4);

		attributes[0].binding = 0;
		attributes[0].location = POSITION;
		attributes[0].format = vk::Format::eR32G32B32Sfloat;
		attributes[0].offset = offsetof(Vertex, position);

		attributes[1].binding = 0;
		attributes[1].location = NORMAL;
		attributes[1].format = vk::Format::eR32G32B32Sfloat;
		attributes[1].offset = offsetof(Vertex, normal);

		attributes[2].binding = 0;
		attributes[2].location = UV;
		attributes[2].format = vk::Format::eR32G32Sfloat;
		attributes[2].offset = offsetof(Vertex, texCoords);

		attributes[3].binding = 0;
		attributes[3].location = TANGENT;
		attributes[3].format = vk::Format::eR32G32B32A32Sfloat;
		attributes[3].offset = offsetof(Vertex, tangent);

		return attributes;
	}
};
