#pragma once

#include <Transform.hpp>
#include <glm/glm.hpp>

class Camera
{
public:
	float m_fovY = 70.0f;
	float m_nearPlane = 0.1f;
	float m_farPlane = 1000.0f;

	float movementSpeed = 50.0f;
	float mouseSensitivity = 1.0f;

	Transform m_transform{};

protected:
	glm::vec3 m_worldUp{0.0f, 1.0f, 0.0f};
	float m_yaw = -90.0f;
	float m_pitch = 0.0f;

public:
	Camera(glm::vec3 position, glm::vec3 worldUp) :
		m_worldUp{worldUp}
	{
		m_transform.SetPosition(position);
	}
	virtual ~Camera() = default;

	virtual void Translate(const glm::vec3& localDirection, float deltaTime) {}
	virtual void Rotate(float dx, float dy) {}
	virtual void Zoom(float scrollDelta) {}

	glm::mat4 GetViewMatrix() const { return glm::inverse(m_transform.GetWorldMatrix()); }
	virtual glm::mat4 GetProjectionMatrix(float aspectRatio) const
	{
		glm::mat4 proj = glm::perspective(glm::radians(m_fovY), aspectRatio, m_nearPlane, m_farPlane);
		return proj;
	}

	virtual void SetTarget(Transform& newTarget, const glm::vec3& offset) {}
};