#pragma once
#include <glm/glm.hpp>
#include <graphics/Vertex.hpp>

namespace Culling
{
	struct AABB
	{
		glm::vec3 min{0.0f};
		glm::vec3 max{0.0f};
	};

	static AABB ComputeLocalAABB(const std::vector<Vertex>& vertices)
	{
		if(vertices.empty()) return {};

		glm::vec3 minPt = vertices[0].position;
		glm::vec3 maxPt = vertices[0].position;

		for(const auto& v : vertices)
		{
			minPt = glm::min(minPt, v.position);
			maxPt = glm::max(maxPt, v.position);
		}

		return {minPt, maxPt};
	}

	static AABB TransformAABB(const AABB& local, const glm::mat4& m)
	{
		glm::vec3 localCenter = (local.min + local.max) * 0.5f;
		glm::vec3 localExtents = (local.max - local.min) * 0.5f;

		glm::vec3 worldCenter = glm::vec3(m * glm::vec4(localCenter, 1.0f));

		glm::mat3 absLinear(
			glm::abs(glm::vec3(m[0])),
			glm::abs(glm::vec3(m[1])),
			glm::abs(glm::vec3(m[2])));
		glm::vec3 worldExtents = absLinear * localExtents;

		return {worldCenter - worldExtents, worldCenter + worldExtents};
	}
}