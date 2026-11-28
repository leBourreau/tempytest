#pragma once

#include "Font.h"
#include "UIElement.h"
#include "graphics/Context.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "graphics/PipelineUtils.hpp"
#include "Color.h"


struct TextVertex
{
	glm::vec2 position;
	glm::vec2 uv;
};

class Text : public UIElement
{
public:
	Text(Context& context, const Font& font, Color color, std::string text,
		 glm::vec2 position, std::size_t fontSize, VulkanResourceFactory& factory);

	const Font& GetFont() const { return m_font; }
	Color GetColor() const { return m_color; }
	std::size_t GetFontSize() const { return m_fontSize; }
	const std::vector<TextVertex>& GetVertices() const { return m_vertices; }
	const std::vector<uint32_t>& GetIndices() const { return m_indices; }
	uint32_t GetIndicesSize() const { return static_cast<uint32_t>(m_indices.size()); }
	vk::Buffer GetVertexBuffer() const { return *m_vertexBuffer.buffer; }
	vk::Buffer GetIndexBuffer() const { return *m_indexBuffer.buffer; }

	void UpdateGeometry(Context& context, VulkanResourceFactory& factory) override;
	void Render(UIRenderer& renderer, const DrawInfo& drawInfo) const override;
	void BuildGeometry() override;
	void CreateBuffers(Context& context, VulkanResourceFactory& factory) override;


private:
	const Font& m_font;
	Color m_color;
	std::string m_text;
	std::size_t m_fontSize;
	std::vector<TextVertex> m_vertices;
	std::vector<uint32_t> m_indices;
	pUtils::MappableBuffer m_vertexBuffer;
	pUtils::MappableBuffer m_indexBuffer;
};