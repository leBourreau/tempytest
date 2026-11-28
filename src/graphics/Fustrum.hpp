#pragma once
#include <glm/glm.hpp>
#include <graphics/Culling.hpp>

struct Fustrum
{
	std::array<glm::vec4, 6> planes;

	static Fustrum FromViewProjection(const glm::mat4& vp)
	{
		Fustrum fustrum{};

		// GLM is column-major : vp[col][row]
		glm::vec4 row0(vp[0][0], vp[1][0], vp[2][0], vp[3][0]);
		glm::vec4 row1(vp[0][1], vp[1][1], vp[2][1], vp[3][1]);
		glm::vec4 row2(vp[0][2], vp[1][2], vp[2][2], vp[3][2]);
		glm::vec4 row3(vp[0][3], vp[1][3], vp[2][3], vp[3][3]);

		fustrum.planes[0] = row3 + row0;
		fustrum.planes[1] = row3 - row0;
		fustrum.planes[2] = row3 + row1;
		fustrum.planes[3] = row3 - row1;
		fustrum.planes[4] = row3 + row2;
		fustrum.planes[5] = row3 - row2;

		for(auto& p : fustrum.planes)
		{
			float len = glm::length(glm::vec3(p));
			if(len > 1e-6f)
				p /= len;
		}

		return fustrum;
	}

	bool IsBoxVisible(const Culling::AABB box) const
	{
		for(const auto& p : planes)
		{
			glm::vec3 normal(p.x, p.y, p.z);

			glm::vec3 pVertex;
			pVertex.x = (normal.x >= 0.0f) ? box.max.x : box.min.x;
			pVertex.y = (normal.y >= 0.0f) ? box.max.y : box.min.y;
			pVertex.z = (normal.z >= 0.0f) ? box.max.z : box.min.z;

			if(glm::dot(normal, pVertex) + p.w < 0.0f)
				return false;
		}
		return true;
	}
};