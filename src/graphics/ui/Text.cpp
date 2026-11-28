#include "Text.h"
#include "UIRenderer.h"

Text::Text(Context& context, const Font& font, Color color, std::string text,
		   glm::vec2 position, std::size_t fontSize, VulkanResourceFactory& factory) :
	m_font(font),
	m_color(color),
	m_text(std::move(text)),
	m_fontSize(fontSize)
{
	m_position = position;
	UpdateGeometry(context, factory);
}

void Text::UpdateGeometry(Context& context, VulkanResourceFactory& factory)
{
	BuildGeometry();
	CreateBuffers(context, factory);
}

void Text::Render(UIRenderer& renderer, const DrawInfo& drawInfo) const
{
	renderer.DrawUIText(*this, drawInfo);
}

//Pour l'instant en pixel, mais coordonnees normalises serait prolly meilleur
void Text::BuildGeometry()
{
	m_vertices.clear();
	m_indices.clear();
	m_vertices.reserve(m_text.size() * 4);
	m_indices.reserve(m_text.size() * 6);
	const float scale = static_cast<float>(m_fontSize);
	glm::vec2 pen = m_position;
	for(unsigned char c : m_text)
	{
		if(c == '\n')
		{
			pen.x = m_position.x;
			pen.y += m_font.GetLineHeight() * scale;
			continue;
		}

		const auto& glyph = m_font.GetGlyph(c);
		const auto& bounds = glyph.m_PlaneBounds;
		// Spaces advance the pen without allocating invisible triangles.
		if(scale > 0 && bounds.m_right > bounds.m_left && bounds.m_top > bounds.m_bottom)
		{
			const auto uv = glyph.GetUVs(m_font.GetAtlasWidth(), m_font.GetAtlasHeight());
			const float left = pen.x + bounds.m_left * scale;
			const float right = pen.x + bounds.m_right * scale;
			const float top = pen.y - bounds.m_top * scale;
			const float bottom = pen.y - bounds.m_bottom * scale;

			const auto base = static_cast<uint32_t>(m_vertices.size());

			m_vertices.push_back({{left, bottom}, uv.bottomLeft});
			m_vertices.push_back({{right, bottom}, uv.bottomRight});
			m_vertices.push_back({{left, top}, uv.topLeft});
			m_vertices.push_back({{right, top}, uv.topRight});

			m_indices.insert(m_indices.end(), {base, base + 1, base + 2, base + 1, base + 3, base + 2});
		}
		pen.x += glyph.m_advance * scale;
	}
}

void Text::CreateBuffers(Context& context, VulkanResourceFactory& factory)
{
	if(m_indices.empty()) return;

	auto upload = [&context, &factory](const void* data, vk::DeviceSize size, vk::BufferUsageFlagBits usage)
	{
		auto buffer = factory.CreateMappableBuffer(size, usage);
		auto device = context.GetDevice();
		auto mapped = device.mapMemory(*buffer.memory, 0, vk::WholeSize);
		std::memcpy(mapped, data, static_cast<std::size_t>(size));
		/// why
		vk::MappedMemoryRange range{};
		range.setMemory(*buffer.memory).setOffset(0).setSize(vk::WholeSize);
		device.flushMappedMemoryRanges({range});
		///
		device.unmapMemory(*buffer.memory);
		return buffer;
	};
	m_vertexBuffer = upload(m_vertices.data(), sizeof(TextVertex) * m_vertices.size(), vk::BufferUsageFlagBits::eVertexBuffer);
	m_indexBuffer = upload(m_indices.data(), sizeof(uint32_t) * m_indices.size(), vk::BufferUsageFlagBits::eIndexBuffer);
}