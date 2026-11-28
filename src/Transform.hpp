#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

class Transform
{
private:
	glm::vec3 localPosition{0.0f};
	glm::quat localRotation{1.0f, 0.0f, 0.0f, 0.0f};
	glm::vec3 localScale{1.0f};

	Transform* parent = nullptr;
	std::vector<Transform*> children;

	void AddChild(Transform* child)
	{
		if(!child) return;
		if(std::find(children.begin(), children.end(), child) == children.end())
		{
			children.push_back(child);
		}
	}
	void RemoveChild(Transform* child)
	{
		if(!child) return;
		children.erase(std::remove(children.begin(), children.end(), child), children.end());
	}

public:
	Transform() = default;

	Transform(const glm::vec3& pos, const glm::quat& rot, const glm::vec3& sca) :
		localPosition{pos},
		localRotation{rot},
		localScale{sca},
		parent{nullptr}
	{}

	// Copies the Transform, but does not copy the parent
	Transform(const Transform& other) :
		localPosition{other.localPosition},
		localRotation{other.localRotation},
		localScale{other.localScale},
		parent{nullptr}
	{}

	Transform& operator=(const Transform& other)
	{
		if(this == &other) return *this;
		localPosition = other.localPosition;
		localRotation = other.localRotation;
		localScale = other.localScale;
		// Keep existing parent or set to nullptr; do not blindly copy raw hierarchy pointers
		return *this;
	}

	Transform(Transform&& other) noexcept :
		localPosition{other.localPosition},
		localRotation{other.localRotation},
		localScale{other.localScale},
		parent{other.parent},
		children{std::move(other.children)}
	{
		other.parent = nullptr;
		other.children.clear();
		RepointChildrenToSelf();
	}

	Transform& operator=(Transform&& other) noexcept
	{
		if(this == &other)
			return *this;

		SetParent(nullptr);
		DetachAllChildren();

		localPosition = other.localPosition;
		localRotation = other.localRotation;
		localScale = other.localScale;
		parent = other.parent;
		children = std::move(other.children);

		other.parent = nullptr;
		other.children.clear();
		RepointChildrenToSelf();
		return *this;
	}

private:
	void RepointChildrenToSelf()
	{
		for(Transform* child : children)
		{
			if(child)
				child->parent = this;
		}
	}

	void DetachAllChildren()
	{
		for(Transform* child : children)
		{
			if(child)
				child->parent = nullptr;
		}
		children.clear();
	}

public:
	~Transform()
	{
		DetachAllChildren();
		SetParent(nullptr);
	}

	// --- Hierarchy ---
	void SetParent(Transform* newParent)
	{
		if(parent == newParent || newParent == this) return;

		if(parent)
		{
			parent->RemoveChild(this);
		}

		parent = newParent;
		if(parent)
		{
			parent->AddChild(this);
		}
	}
	Transform* GetParent() const { return parent; }

	// --- Matrices ---
	glm::mat4 GetWorldMatrix() const
	{
		glm::mat4 local = glm::translate(glm::mat4(1.0f), localPosition) *
						  glm::mat4(localRotation) *
						  glm::scale(glm::mat4(1.0f), localScale);

		if(parent) { return parent->GetWorldMatrix() * local; }

		return local;
	}

	// --- Rotations & Directions ---
	glm::quat GetWorldRotation() const
	{
		if(parent) return parent->GetWorldRotation() * localRotation;
		return localRotation;
	}

	glm::vec3 GetLocalForward() const { return localRotation * glm::vec3(0.0f, 0.0f, -1.0f); }
	glm::vec3 GetLocalRight() const { return localRotation * glm::vec3(1.0f, 0.0f, 0.0f); }
	glm::vec3 GetLocalUp() const { return localRotation * glm::vec3(0.0f, 1.0f, 0.0f); }

	glm::vec3 GetWorldForward() const { return GetWorldRotation() * glm::vec3(0.0f, 0.0f, -1.0f); }
	glm::vec3 GetWorldRight() const { return GetWorldRotation() * glm::vec3(1.0f, 0.0f, 0.0f); }
	glm::vec3 GetWorldUp() const { return GetWorldRotation() * glm::vec3(0.0f, 1.0f, 0.0f); }

	glm::vec3 GetLocalPosition() const { return localPosition; }
	glm::vec3 GetWorldPosition() const { return glm::vec3(GetWorldMatrix()[3]); }

	// --- Setters ---
	void SetPosition(const glm::vec3& newPos) { localPosition = newPos; }

	void SetRotation(const glm::quat& newRot) { localRotation = glm::normalize(newRot); }
	void SetRotation(const glm::vec3& eulerAngleDeg) { SetRotation(glm::quat(glm::radians(eulerAngleDeg))); }

	void SetScale(const glm::vec3& newSca) { localScale = newSca; }
	void SetScale(float newSca) { SetScale(glm::vec3{newSca}); }

	// --- Transformations ---
	void Translate(const glm::vec3& translation, bool worldSpace = false)
	{
		if(worldSpace && parent)
		{
			glm::quat parentWorldRot = parent->GetWorldRotation();
			localPosition += glm::inverse(parentWorldRot) * translation;
		}
		else
		{
			localPosition += translation;
		}
	}

	void Rotate(const glm::quat& rotDelta, bool worldSpace = false)
	{
		if(worldSpace && parent)
		{
			glm::quat parentWorldRot = parent->GetWorldRotation();
			glm::quat localRotDelta = glm::inverse(parentWorldRot) * rotDelta * parentWorldRot;
			localRotation = glm::normalize(localRotDelta * localRotation);
		}
		else
		{
			localRotation = glm::normalize(localRotation * rotDelta);
		}
	}
	void Rotate(float angleDeg, const glm::vec3& axis, bool worldSpace = false) { Rotate(glm::angleAxis(glm::radians(angleDeg), glm::normalize(axis)), worldSpace); }

	void RotateAround(const glm::vec3& point, const glm::vec3& axis, float angleDeg)
	{
		float rad = glm::radians(angleDeg);
		glm::quat rot = glm::angleAxis(rad, axis);

		glm::vec3 worldPos = GetWorldPosition();
		glm::vec3 dir = worldPos - point;
		dir = rot * dir;
		glm::vec3 newWorldPos = point + dir;

		if(parent)
		{
			glm::mat4 invParentMat = glm::inverse(parent->GetWorldMatrix());
			localPosition = glm::vec3(invParentMat * glm::vec4(newWorldPos, 1.0f));
		}
		else
		{
			localPosition = newWorldPos;
		}

		Rotate(rot, true);
	}

	void Scale(float sca) { localScale *= sca; }
	void Scale(const glm::vec3& sca) { localScale *= sca; }

	void AlignUp(const glm::vec3& currentUp, const glm::vec3& newUp = glm::vec3(0.0f, -1.0f, 0.0f))
	{
		glm::vec3 normCurrent = glm::normalize(currentUp);
		glm::vec3 normTarget = glm::normalize(newUp);

		float dot = glm::dot(normCurrent, normTarget);
		if(dot > 0.9999f) return;

		if(dot < -0.9999f)
		{
			glm::vec3 ortho = glm::abs(normCurrent.x) > 0.9f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
			glm::quat flip = glm::angleAxis(glm::pi<float>(), glm::normalize(glm::cross(normCurrent, ortho)));
			localRotation = glm::normalize(flip * localRotation);
			return;
		}
	}
};