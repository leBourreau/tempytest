#pragma once

#include "graphics/DrawInfo.hpp"
#include "graphics/VulkanDef.h"
#include "graphics/ui/UIElement.h"
#include <GameObject.hpp>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <camera/Camera.hpp>
#include <graphics/VulkanResourceFactory.h>

#include <physics/Physics.h>
#include <utility>
#include <vector>



class Scene
{
protected:
	std::vector<std::shared_ptr<Camera>> m_cameras;
	std::shared_ptr<Camera> m_activeCamera;

	Physics m_physics;

public:
	std::vector<std::unique_ptr<GameObject>> m_gameObjects;
	const std::vector<const UIElement*>& GetUIElements() const { return m_uiElements; }
	// Elements remain owned by the caller and must outlive their registration.
	void SetUIElements(std::vector<const UIElement*> elements)
	{
		std::erase(elements, nullptr);
		m_uiElements = std::move(elements);
	}

	virtual void Restart() = 0;

	Scene()
	{
	}

	virtual ~Scene() = default;

	virtual void InitializeGPUResources(const vk::RenderPass&) = 0;

	virtual void AddCamera(std::shared_ptr<Camera> camera)
	{
		m_cameras.push_back(camera);
		if(!m_activeCamera) { m_activeCamera = camera; }
	}
	virtual void SetActiveCamera(size_t index)
	{
		if(index < m_cameras.size()) { m_activeCamera = m_cameras[index]; }
	}
	virtual std::shared_ptr<Camera> GetActiveCamera() const { return m_activeCamera; }

	virtual void AddGameObject(std::unique_ptr<GameObject> obj) { m_gameObjects.push_back(std::move(obj)); }

	virtual void Update(double dt)
	{
		m_currentTime += dt;
	}
	virtual void Draw(const DrawInfo&) = 0;

protected:
	double m_currentTime = 0;

private:
	std::vector<const UIElement*> m_uiElements;
};
