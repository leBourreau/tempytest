#include "TriangleScene.h"
#include <glm/vec3.hpp>

namespace
{
	struct VERTEX
	{
		glm::vec3 position;
		uint32_t color;
	};

	enum VERTEX_ATTRIBUTES
	{
		POSITION,
		COLOR,
	};

	constexpr int g_vertexCount = 3;
}

// clang-format off
static const VERTEX g_vertices[g_vertexCount] =
{
	{ { -0.5f, -0.5f,  0.0f}, 0xFFF000FF },
	{ { -0.5f,  0.5f,  0.0f}, 0xFF00FF00 },
	{ {  0.5f,  0.5f,  0.0f}, 0xFFFF0000 },
};
// clang-format on

TriangleScene::TriangleScene(Context& context)
    : m_context(context)
{
	CreateVertexBuffer();
	CreatePipelineLayout();
}

void TriangleScene::CreateVertexBuffer()
{
	auto bufferCreateInfo = vk::BufferCreateInfo{};
	bufferCreateInfo.setSize(sizeof(g_vertices));
	bufferCreateInfo.setUsage(vk::BufferUsageFlagBits::eVertexBuffer);
	m_vertexBuffer = m_context.GetDevice().createBufferUnique(bufferCreateInfo);

	auto memoryReqs = m_context.GetDevice().getBufferMemoryRequirements(*m_vertexBuffer);

	uint32_t memoryTypeIndex = m_context.GetMemoryTypeIndex(memoryReqs.memoryTypeBits,
	                                                        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eDeviceLocal);
	assert(memoryTypeIndex != -1);

	auto memoryAllocateInfo = vk::MemoryAllocateInfo{};
	memoryAllocateInfo.setAllocationSize(memoryReqs.size);
	memoryAllocateInfo.setMemoryTypeIndex(memoryTypeIndex);
	m_vertexBufferMemory = m_context.GetDevice().allocateMemoryUnique(memoryAllocateInfo);

	m_context.GetDevice().bindBufferMemory(*m_vertexBuffer, *m_vertexBufferMemory, {});

	{
		auto bufferPtr = m_context.GetDevice().mapMemory(*m_vertexBufferMemory, {}, vk::WholeSize);
		memcpy(bufferPtr, g_vertices, sizeof(g_vertices));
		m_context.GetDevice().unmapMemory(*m_vertexBufferMemory);
	}
}

void TriangleScene::CreatePipelineLayout()
{
	auto pipelineLayoutCreateInfo = vk::PipelineLayoutCreateInfo{};
	m_pipelineLayout = m_context.GetDevice().createPipelineLayoutUnique(pipelineLayoutCreateInfo);
}

void TriangleScene::CreatePipeline(vk::RenderPass renderPass)
{
	auto vsModule = m_context.CreateShaderModuleFromFile("./shaders_out/triangle.vert.spv");
	auto psModule = m_context.CreateShaderModuleFromFile("./shaders_out/triangle.frag.spv");

	std::array<vk::PipelineShaderStageCreateInfo, 2> shaderStages;
	shaderStages[0].setModule(*vsModule);
	shaderStages[0].setStage(vk::ShaderStageFlagBits::eVertex);
	shaderStages[0].setPName("main");

	shaderStages[1].setModule(*psModule);
	shaderStages[1].setStage(vk::ShaderStageFlagBits::eFragment);
	shaderStages[1].setPName("main");

	std::vector<vk::VertexInputAttributeDescription> vertexAttributes;

	//Position Attribute
	{
		auto vertexAttribute = vk::VertexInputAttributeDescription{};
		vertexAttribute.setBinding(0);
		vertexAttribute.setLocation(POSITION);
		vertexAttribute.setFormat(vk::Format::eR32G32B32Sfloat);
		vertexAttribute.setOffset(offsetof(VERTEX, position));
		vertexAttributes.push_back(vertexAttribute);
	}

	//Color Attribute
	{
		auto vertexAttribute = vk::VertexInputAttributeDescription{};
		vertexAttribute.setBinding(0);
		vertexAttribute.setLocation(COLOR);
		vertexAttribute.setFormat(vk::Format::eR8G8B8A8Unorm);
		vertexAttribute.setOffset(offsetof(VERTEX, color));
		vertexAttributes.push_back(vertexAttribute);
	}

	auto vertexBinding = vk::VertexInputBindingDescription{};
	vertexBinding.setInputRate(vk::VertexInputRate::eVertex);
	vertexBinding.setStride(sizeof(VERTEX));

	auto vertexInputState = vk::PipelineVertexInputStateCreateInfo{};
	vertexInputState.setVertexAttributeDescriptions(vertexAttributes);
	vertexInputState.setVertexBindingDescriptions({vertexBinding});

	auto inputAssemblyState = vk::PipelineInputAssemblyStateCreateInfo{};
	inputAssemblyState.setTopology(vk::PrimitiveTopology::eTriangleList);

	auto rasterizationState = vk::PipelineRasterizationStateCreateInfo{};
	rasterizationState.setLineWidth(1.0f);

	auto viewportState = vk::PipelineViewportStateCreateInfo{};
	viewportState.viewportCount = 1;
	viewportState.scissorCount = 1;

	auto depthStencilState = vk::PipelineDepthStencilStateCreateInfo{};

	auto colorAttachmentBlendState = vk::PipelineColorBlendAttachmentState{};
	colorAttachmentBlendState.colorWriteMask =
	    vk::ColorComponentFlagBits::eR |
	    vk::ColorComponentFlagBits::eG |
	    vk::ColorComponentFlagBits::eB |
	    vk::ColorComponentFlagBits::eA;

	std::array<vk::PipelineColorBlendAttachmentState, 1> colorAttachmentBlendStates = {colorAttachmentBlendState};
	auto colorBlendState = vk::PipelineColorBlendStateCreateInfo{};
	colorBlendState.setAttachments(colorAttachmentBlendStates);

	std::array<vk::DynamicState, 2> dynamicStates = {vk::DynamicState::eViewport, vk::DynamicState::eScissor};
	auto dynamicState = vk::PipelineDynamicStateCreateInfo{};
	dynamicState.setDynamicStates(dynamicStates);

	auto multisampleState = vk::PipelineMultisampleStateCreateInfo{};
	multisampleState.rasterizationSamples = vk::SampleCountFlagBits::e1;

	vk::GraphicsPipelineCreateInfo createInfo = {};
	createInfo.setStages(shaderStages);
	createInfo.setRenderPass(renderPass);
	createInfo.setLayout(*m_pipelineLayout);
	createInfo.setPVertexInputState(&vertexInputState);
	createInfo.setPInputAssemblyState(&inputAssemblyState);
	createInfo.setPRasterizationState(&rasterizationState);
	createInfo.setPDepthStencilState(&depthStencilState);
	createInfo.setPViewportState(&viewportState);
	createInfo.setPDynamicState(&dynamicState);
	createInfo.setPColorBlendState(&colorBlendState);
	createInfo.setPMultisampleState(&multisampleState);

	auto result = m_context.GetDevice().createGraphicsPipelineUnique({}, createInfo);
	m_pipeline = std::move(result.value);
}

void TriangleScene::Draw(const DrawInfo& drawInfo)
{
	if(!m_pipeline)
	{
		CreatePipeline(drawInfo.renderPass);
	}

	drawInfo.commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *m_pipeline);
	drawInfo.commandBuffer.bindVertexBuffers(0, {*m_vertexBuffer}, {0});
	drawInfo.commandBuffer.draw(g_vertexCount, 1, 0, 0);
}