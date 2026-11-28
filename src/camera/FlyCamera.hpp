#pragma once

#include "Camera.hpp"
#include <glm/glm.hpp>

class FlyCamera : public Camera
{
public:
	FlyCamera(glm::vec3 position, glm::vec3 worldUp) :
	    Camera(position, worldUp) {}

	void Translate(const glm::vec3& localDirection, float deltaTime) override
	{
		glm::vec3 worldMoveDelta =
		    m_transform.GetWorldRotation() *
		    localDirection *
		    movementSpeed *
		    deltaTime;

		m_transform.Translate(worldMoveDelta, true);
	}

	void Rotate(float dx, float dy) override
	{
		m_yaw -= dx * mouseSensitivity;
		m_pitch -= dy * mouseSensitivity;

		m_pitch = glm::clamp(m_pitch, -89.0f, 89.0f);

		glm::quat qYaw = glm::angleAxis(glm::radians(m_yaw), glm::vec3(0.0f, 1.0f, 0.0f));
		glm::quat qPitch = glm::angleAxis(glm::radians(m_pitch), glm::vec3(1.0f, 0.0f, 0.0f));

		m_transform.SetRotation(qYaw * qPitch);
	}
};
