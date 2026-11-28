#include "Container.h"
#include "UIRenderer.h"

Container::Container(Context& context, Color color, glm::vec2 position, glm::vec2 size, VulkanResourceFactory& factory, float radius) :
	m_radius{radius}, m_color{color}, m_size{size}, m_text{nullptr}
{
	m_position = position;
	UpdateGeometry(context, factory);
}

Container::Container(Context& context, Color color, glm::vec2 position, glm::vec2 size, Text text, VulkanResourceFactory& factory, float radius) :
	m_radius{radius}, m_color{color}, m_size{size}, m_textOffset{text.m_position}, m_text{std::make_unique<Text>(std::move(text))}
{
	m_position = position;
	UpdateGeometry(context, factory);
}

void Container::UpdateGeometry(Context& context, VulkanResourceFactory& factory)
{
	BuildGeometry();
	CreateBuffers(context, factory);

	if(m_text)
	{
		m_text->m_position = m_position + m_textOffset;
		m_text->UpdateGeometry(context, factory);
	}
}

void Container::Render(UIRenderer& renderer, const DrawInfo& drawInfo) const
{
	renderer.DrawUIContainer(*this, drawInfo);

	if(m_text)
		m_text->Render(renderer, drawInfo);
}

void Container::BuildGeometry()
{
	m_vertices.clear();
	m_indices.clear();
	m_vertices.reserve(4);
	m_indices.reserve(6);

	assert(m_size.x > 0);
	assert(m_size.y > 0);

	const float left = m_position.x - m_size.x / 2;
	const float right = m_position.x + m_size.x / 2;
	const float top = m_position.y - m_size.y / 2;
	const float bottom = m_position.y + m_size.y / 2;

	m_vertices = {{left, bottom},
				  {right, bottom},
				  {left, top},
				  {right, top}};

	m_indices = {0, 1, 2, 1, 2, 3};

	if(!m_text)
	{
		return;
	}
}

void Container::CreateBuffers(Context& context, VulkanResourceFactory& factory)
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
	m_vertexBuffer = upload(m_vertices.data(), sizeof(glm::vec2) * m_vertices.size(), vk::BufferUsageFlagBits::eVertexBuffer);
	m_indexBuffer = upload(m_indices.data(), sizeof(uint32_t) * m_indices.size(), vk::BufferUsageFlagBits::eIndexBuffer);
}