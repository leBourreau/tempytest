#include "UIRenderer.h"
#include "Container.h"
#include "Text.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <graphics/VulkanResourceFactory.h>
#include <stdexcept>

namespace
{
	struct TextConstants
	{
		glm::vec2 viewportSize;
		float screenPxRange;
		float padding = 0.0f;
		glm::vec4 color;
	};
	static_assert(offsetof(TextConstants, color) == 16 && sizeof(TextConstants) == 32);
	constexpr auto TextStages = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;

	struct ContainerConstants
	{
		glm::vec2 viewportSize;
		glm::vec2 position;
		glm::vec2 size;
		float radius;
		float borderWidth;
		glm::vec4 color;
	};
	static_assert(offsetof(ContainerConstants, color) == 32 && sizeof(ContainerConstants) == 48);
	constexpr auto ContainerStages = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;
}

UIRenderer::UIRenderer(Context& context, VulkanResourceFactory& factory) :
	m_context(context),
	m_vulkanFactory(factory),
	m_font("./assets/fonts/atlas.png", "./assets/fonts/atlas.json")
{
	m_atlasSampler = m_context.GetDevice().createSamplerUnique(vk::SamplerCreateInfo{
		{},									  // flags
		vk::Filter::eLinear,				  // magFilter
		vk::Filter::eLinear,				  // minFilter
		vk::SamplerMipmapMode::eLinear,		  // mipmapMode
		vk::SamplerAddressMode::eClampToEdge, // addressModeU
		vk::SamplerAddressMode::eClampToEdge, // addressModeV
		vk::SamplerAddressMode::eClampToEdge, // addressModeW
		0.0f,								  // mipLodBias
		vk::False,							  // anisotropyEnable
		1.0f,								  // maxAnisotropy
		vk::False,							  // compareEnable
		vk::CompareOp::eNever,				  // compareOp
		0.0f,								  // minLod
		vk::LodClampNone					  // maxLod
	});
}

void UIRenderer::InitializeUIPipelines(vk::RenderPass renderPass)
{
	auto device = m_context.GetDevice();

	//image
	m_atlasTexture = m_vulkanFactory.LoadImageFromDisk(m_font.GetAtlasTexturePath().c_str());
	assert(m_atlasTexture.image && "Cannot load font atlas texture");

	// descriptor pool
	{
		vk::DescriptorPoolSize poolSize{vk::DescriptorType::eCombinedImageSampler, 1};
		vk::DescriptorPoolCreateInfo poolInfo{};
		poolInfo.setMaxSets(1).setPoolSizes(poolSize);
		m_descriptorPool = device.createDescriptorPoolUnique(poolInfo);
	}

	// descriptor set layout
	{
		vk::DescriptorSetLayoutBinding binding{};
		binding.setBinding(0).setDescriptorType(vk::DescriptorType::eCombinedImageSampler);
		binding.setDescriptorCount(1).setStageFlags(vk::ShaderStageFlagBits::eFragment);
		vk::DescriptorSetLayoutCreateInfo layoutInfo{};
		layoutInfo.setBindings(binding);
		m_descriptorSetLayout = device.createDescriptorSetLayoutUnique(layoutInfo);
	}

	// allocation
	{
		vk::DescriptorSetAllocateInfo allocInfo{};
		allocInfo.setDescriptorPool(*m_descriptorPool).setSetLayouts(*m_descriptorSetLayout);
		m_descriptorSet = device.allocateDescriptorSets(allocInfo)[0];
	}

	// descriptor set write
	{
		vk::DescriptorImageInfo imageInfo{};
		imageInfo.setImageLayout(vk::ImageLayout::eShaderReadOnlyOptimal);
		imageInfo.setImageView(*m_atlasTexture.imageView).setSampler(*m_atlasSampler);

		vk::WriteDescriptorSet write{};
		write.setDstSet(m_descriptorSet).setDstBinding(0);
		write.setDescriptorType(vk::DescriptorType::eCombinedImageSampler).setImageInfo(imageInfo);
		device.updateDescriptorSets(1, &write, 0, nullptr);
	}

	{
		pUtils::EffectCreationInfo creationInfo{};
		creationInfo.stages = {
			{"./shaders_out/msdf.vert.spv", vk::ShaderStageFlagBits::eVertex},
			{"./shaders_out/msdf.frag.spv", vk::ShaderStageFlagBits::eFragment}};
		creationInfo.config = pUtils::PipelineConfig::DefaultUI();
		creationInfo.descriptorSetlayouts = {m_descriptorSetLayout.get()};
		creationInfo.pushConstantSize = sizeof(TextConstants);
		creationInfo.pushConstantStages = TextStages;
		creationInfo.renderPass = renderPass;

		creationInfo.vertexBindingDescription = {0, sizeof(TextVertex), vk::VertexInputRate::eVertex};
		creationInfo.vertexAttributeDescriptions = {
			vk::VertexInputAttributeDescription{0, 0, vk::Format::eR32G32Sfloat, offsetof(TextVertex, position)},
			vk::VertexInputAttributeDescription{1, 0, vk::Format::eR32G32Sfloat, offsetof(TextVertex, uv)}};

		m_pipelines.text = m_vulkanFactory.CreateEffectTemplate(creationInfo);
	}

	// container pipeline
	{
		pUtils::EffectCreationInfo creationInfo{};
		creationInfo.stages = {
			{"./shaders_out/container.vert.spv", vk::ShaderStageFlagBits::eVertex},
			{"./shaders_out/container.frag.spv", vk::ShaderStageFlagBits::eFragment}};
		creationInfo.config = pUtils::PipelineConfig::DefaultUI();
		creationInfo.pushConstantSize = sizeof(ContainerConstants);
		creationInfo.pushConstantStages = ContainerStages;
		creationInfo.renderPass = renderPass;
		creationInfo.vertexBindingDescription = {0, sizeof(glm::vec2), vk::VertexInputRate::eVertex};
		creationInfo.vertexAttributeDescriptions = {
			vk::VertexInputAttributeDescription{0, 0, vk::Format::eR32G32Sfloat, offsetof(glm::vec2, x)}};
		m_pipelines.container = m_vulkanFactory.CreateEffectTemplate(creationInfo);
	}
}

void UIRenderer::DrawUIText(const Text& text, const DrawInfo& drawInfo)
{
	const auto extent = m_context.GetSurfaceExtents();
	if(extent.width == 0 || extent.height == 0)
		return;

	// SHOULD NEVER HAPPEN
	if(!m_pipelines.text.pipeline) InitializeUIPipelines(drawInfo.renderPass);

	const auto color = text.GetColor();
	TextConstants constants{};
	constants.viewportSize = {static_cast<float>(extent.width), static_cast<float>(extent.height)};
	constants.screenPxRange = std::max(1.0f,
									   text.GetFont().GetDistanceRange() *
										   static_cast<float>(text.GetFontSize()) /
										   text.GetFont().GetAtlasSize());
	constants.color = {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 1.0f};

	auto commandBuffer = drawInfo.commandBuffer;
	commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *m_pipelines.text.pipeline);
	commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *m_pipelines.text.layout, 0, {m_descriptorSet}, {});
	commandBuffer.pushConstants(*m_pipelines.text.layout, TextStages, 0, sizeof(constants), &constants);
	commandBuffer.bindVertexBuffers(0, {text.GetVertexBuffer()}, {0});
	commandBuffer.bindIndexBuffer(text.GetIndexBuffer(), 0, vk::IndexType::eUint32);
	commandBuffer.drawIndexed(text.GetIndicesSize(), 1, 0, 0, 0);
}

void UIRenderer::DrawUIContainer(const Container& container, const DrawInfo& drawInfo)
{
	const auto extent = m_context.GetSurfaceExtents();
	if(extent.width == 0 || extent.height == 0)
		return;

	if(!m_pipelines.container.pipeline)
		InitializeUIPipelines(drawInfo.renderPass);

	ContainerConstants constants{};
	const auto color = container.GetColor();
	constants.color = {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, 1.0f};
	constants.position = container.GetPosition();
	constants.radius = container.GetRadius();
	constants.size = container.GetSize();
	constants.viewportSize = {static_cast<float>(extent.width), static_cast<float>(extent.height)};

	auto commandBuffer = drawInfo.commandBuffer;
	commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *m_pipelines.container.pipeline);
	commandBuffer.pushConstants(*m_pipelines.container.layout, ContainerStages, 0, sizeof(constants), &constants);
	commandBuffer.bindVertexBuffers(0, {container.GetVertexBuffer()}, {0});
	commandBuffer.bindIndexBuffer(container.GetIndexBuffer(), 0, vk::IndexType::eUint32);
	commandBuffer.drawIndexed(container.GetIndicesSize(), 1, 0, 0, 0);
}