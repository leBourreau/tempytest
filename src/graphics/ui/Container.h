#include "Color.h"
#include "Text.h"
#include "memory"
#include <graphics/Context.h>
#pragma once

class Container : public UIElement
{
public:
	Container(Context& context, Color color, glm::vec2 position, glm::vec2 size, VulkanResourceFactory& factory, float radius = 0);
	Container(Context& context, Color color, glm::vec2 position, glm::vec2 size, Text text, VulkanResourceFactory& factory, float radius = 0);
	
	void UpdateGeometry(Context& context, VulkanResourceFactory& factory) override;
	void BuildGeometry() override;
	void CreateBuffers(Context& context, VulkanResourceFactory& factory) override;
	void Render(UIRenderer& renderer, const DrawInfo& drawInfo) const override;
	
	~Container() = default;
	Color GetColor() const { return m_color; }
	glm::vec2 GetPosition() const { return m_position; }
	float GetRadius() const { return m_radius; }
	glm::vec2 GetSize() const { return m_size; }
	uint32_t GetIndicesSize() const { return static_cast<uint32_t>(m_indices.size()); }
	vk::Buffer GetVertexBuffer() const { return *m_vertexBuffer.buffer; }
	vk::Buffer GetIndexBuffer() const { return *m_indexBuffer.buffer; }


private:
	Color m_color;
	float m_radius;
	glm::vec2 m_size;
	std::unique_ptr<Text> m_text;

	std::vector<glm::vec2> m_vertices;
	std::vector<uint32_t> m_indices;
	pUtils::MappableBuffer m_vertexBuffer;
	pUtils::MappableBuffer m_indexBuffer;
	glm::vec2 m_textOffset;
};
