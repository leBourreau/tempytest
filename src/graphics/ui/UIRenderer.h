#pragma once

#include "graphics/Context.h"
#include "graphics/DrawInfo.hpp"
#include "graphics/ui/Font.h"
#include <graphics/PipelineUtils.hpp>
#include <graphics/RenderObjectTypes.hpp>
#include <graphics/VulkanResourceFactory.h>

class Text;
class Container;

class UIRenderer
{
public:
	UIRenderer(Context& context, VulkanResourceFactory& factory);
	void InitializeUIPipelines(vk::RenderPass renderPass);
	void DrawUIText(const Text& text, const DrawInfo& drawInfo);

	void DrawUIContainer(const Container& container, const DrawInfo& drawInfo);

private:

	Context& m_context;
	VulkanResourceFactory& m_vulkanFactory;

	const Font m_font;

	struct
	{
		ROTs::EffectTemplate text;
		ROTs::EffectTemplate container;
	} m_pipelines;

	pUtils::SampledImage m_atlasTexture;

	vk::UniqueSampler m_atlasSampler;

	vk::UniqueDescriptorPool m_descriptorPool;
	vk::UniqueDescriptorSetLayout m_descriptorSetLayout;
	vk::DescriptorSet m_descriptorSet;

	struct
	{
		glm::mat4 invViewProj;
	} PushConstant;
};