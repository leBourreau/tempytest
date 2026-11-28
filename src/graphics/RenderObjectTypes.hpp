#pragma once

#include <graphics/Culling.hpp>
#include <graphics/PipelineUtils.hpp>
#include <graphics/VulkanDef.h>
#include <vector>

namespace ROTs
{
	struct GeometryData
	{
		pUtils::MappableBuffer vertexBuffer;
		pUtils::MappableBuffer indexBuffer;
		uint32_t indexCount = 0;

		Culling::AABB localAABB{};
	};

	struct EffectTemplate
	{
		vk::UniquePipeline pipeline;
		vk::UniquePipelineLayout layout;
		std::vector<vk::DescriptorSetLayout> descriptorSetlayouts;
	};

	struct Material
	{
		EffectTemplate* effectTemplate = nullptr;
		vk::DescriptorSet descriptorSet; // one currently, could be more

		bool isTransparent = false;

		uint32_t diffuseTextureIndex;
		uint32_t normalTextureIndex;

		pUtils::MappableBuffer materialUBOBuffer;
	};
}