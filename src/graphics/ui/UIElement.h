#pragma once
#include "graphics/DrawInfo.hpp"
#include <glm/glm.hpp>
#include <graphics/Context.h>
#include <graphics/VulkanResourceFactory.h>

class UIRenderer;

class UIElement
{

public:
	glm::vec2 m_position;

	virtual void Render(UIRenderer& renderer, const DrawInfo& drawInfo) const = 0;	
	
	virtual void BuildGeometry() = 0;
	virtual void CreateBuffers(Context& context, VulkanResourceFactory& factory) = 0;
	virtual void UpdateGeometry(Context& context, VulkanResourceFactory& factory) = 0;
	
	virtual ~UIElement() = default;

};