#pragma once
#include <Transform.hpp>
#include <physics/Physics.h>
#include <glm/vec3.hpp>

namespace ROTs
{
	struct Material;
	struct GeometryData;
}

class GameObject
{
public:
	Transform transform;
	Physics::BodyHandle bodyID;
	bool isDynamic = true; // True = physics drives transform; False = transform drives physics

	glm::vec3 m_initialPosition;

	bool isCheckpoint;

	ROTs::GeometryData* m_mesh = nullptr;
	ROTs::Material* m_material = nullptr;
	float uvScale = 1.0f;
};