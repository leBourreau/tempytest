#pragma once

#include "Camera.hpp"
#include <glm/glm.hpp>

class OrbitCamera : public Camera
{
private:
	glm::vec3 m_target{0.0f};
	float m_distance = 10.0f;
	float m_minDistance = 1.0f;
	float m_maxDistance = 100.0f;

	void UpdateCameraTransform()
	{
		glm::quat qPitch = glm::angleAxis(glm::radians(m_pitch), glm::vec3(1.0f, 0.0f, 0.0f));
		glm::quat qYaw = glm::angleAxis(glm::radians(m_yaw), glm::vec3(0.0f, 1.0f, 0.0f));
		glm::quat orientation = qYaw * qPitch;

		glm::vec3 offset = orientation * glm::vec3(0.0f, 0.0f, m_distance);

		m_transform.SetPosition(m_target + offset);
		m_transform.SetRotation(orientation);
	}

public:
	OrbitCamera(glm::vec3 target, float distance, glm::vec3 worldUp) :
		Camera(target + glm::vec3(0.0f, 0.0f, distance), worldUp),
		m_target{target},
		m_distance{distance}
	{
		UpdateCameraTransform();
	}

	void Rotate(float dx, float dy) override
	{
		m_yaw -= dx * mouseSensitivity;
		m_pitch -= dy * mouseSensitivity;

		m_pitch = glm::clamp(m_pitch, -89.0f, 89.0f);
		UpdateCameraTransform();
	}

	void Zoom(float scrollDelta) override
	{
		m_distance -= scrollDelta * (m_distance * 0.1f);
		m_distance = glm::clamp(m_distance, m_minDistance, m_maxDistance);

		UpdateCameraTransform();
	}

	void SetTarget(Transform& newTarget, const glm::vec3& offset) override
	{
		m_target = newTarget.GetLocalPosition() + offset;
		m_transform.SetParent(&newTarget);
		UpdateCameraTransform();
	}
};
