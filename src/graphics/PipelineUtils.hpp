#pragma once

#include <glm/glm.hpp>
#include <graphics/VulkanDef.h>
#include <optional>

namespace pUtils
{
	struct PipelineConfig
	{
		vk::PolygonMode polygonMode = vk::PolygonMode::eFill;
		vk::CullModeFlags cullMode = vk::CullModeFlagBits::eBack;
		vk::FrontFace frontFace = vk::FrontFace::eCounterClockwise;

		bool depthTestEnable = true;
		bool depthWriteEnable = true;
		vk::CompareOp depthCompareOp = vk::CompareOp::eLess;

		bool blendEnable = false;
		vk::ColorComponentFlags colorWriteMask =
			vk::ColorComponentFlagBits::eR |
			vk::ColorComponentFlagBits::eG |
			vk::ColorComponentFlagBits::eB |
			vk::ColorComponentFlagBits::eA;

		// Pre-configured defaults
		static PipelineConfig DefaultOpaque()
		{
			PipelineConfig config;
			config.polygonMode = vk::PolygonMode::eFill;
			config.cullMode = vk::CullModeFlagBits::eBack;
			config.depthTestEnable = true;
			config.depthWriteEnable = true;
			config.blendEnable = false;
			return config;
		}

		static PipelineConfig DefaultWireframe()
		{
			PipelineConfig config = DefaultOpaque();
			config.polygonMode = vk::PolygonMode::eLine;
			config.cullMode = vk::CullModeFlagBits::eNone;
			return config;
		}

		static PipelineConfig DefaultTransparent()
		{
			PipelineConfig config = DefaultOpaque();
			config.cullMode = vk::CullModeFlagBits::eNone;
			config.depthWriteEnable = false;
			config.blendEnable = true;
			return config;
		}

		static PipelineConfig DefaultSkybox()
		{
			PipelineConfig config = DefaultOpaque();
			config.cullMode = vk::CullModeFlagBits::eNone;
			config.frontFace = vk::FrontFace::eCounterClockwise;
			config.depthWriteEnable = false;
			config.depthCompareOp = vk::CompareOp::eLessOrEqual;
			return config;
		}

		static PipelineConfig DefaultUI()
		{
			PipelineConfig config = DefaultOpaque();
			config.cullMode = vk::CullModeFlagBits::eNone;
			config.frontFace = vk::FrontFace::eCounterClockwise;
			config.depthWriteEnable = false;
			config.depthTestEnable = false;
			config.blendEnable = true;
			config.depthCompareOp = vk::CompareOp::eLessOrEqual;
			return config;
		}
	};

	struct ShaderStageInfo
	{
		const char* filepath;
		vk::ShaderStageFlagBits usage;
	};

	struct EffectCreationInfo
	{
		std::vector<ShaderStageInfo> stages;
		PipelineConfig config;

		std::vector<vk::DescriptorSetLayout> descriptorSetlayouts;
		uint32_t pushConstantSize = 0;
		vk::ShaderStageFlags pushConstantStages = vk::ShaderStageFlagBits::eVertex;

		vk::RenderPass renderPass;

		std::optional<vk::VertexInputBindingDescription> vertexBindingDescription;
		std::vector<vk::VertexInputAttributeDescription> vertexAttributeDescriptions;
	};

	struct SampledImage
	{
		vk::UniqueImage image;
		vk::UniqueDeviceMemory memory;
		vk::UniqueImageView imageView;
	};

	struct MappableBuffer
	{
		vk::UniqueBuffer buffer;
		vk::UniqueDeviceMemory memory;
	};
}

namespace pUBO
{
	struct GlobalUBO
	{
		glm::mat4 view;
		glm::mat4 projection;
		glm::vec4 cameraPosition;
		glm::vec4 lightDirection;
		//float time;
	};

	struct PhongMaterialUBO
	{
		glm::vec4 ambientColor = {1.0f, 1.0f, 1.0f, 0.1f};
		glm::vec4 diffuseColor = {1.0f, 0.0f, 0.0f, 0.75f};
		glm::vec4 specularColor = {0.5f, 0.5f, 0.5f, 0.45f};
		float shininess = 64.0f;
		uint32_t hasTexture = 0; // 0 = solid color, 1 = sample texture
		uint32_t hasNormals = 0; // 0 = mesh normals, 1 = normal texture

		// Padding bytes if necessary for Vulkan std140 alignment rules
		//float padding[2] = {0.0f, 0.0f};
	};

	struct HologramMaterialUBO
	{
		glm::vec4 diffuseColor = {1.0f, 0.0f, 0.0f, 0.75f};
		uint32_t hasTexture = 0; // not sure if I need these here, but could be useful
		uint32_t hasNormals = 0; // not sure if I need these here, but could be useful
	};
}

namespace pPushConstants
{
	struct PhongMaterialPC
	{
		glm::mat4 worldMatrix;
		float uvScale;
		uint32_t diffuseTextureIndex;
		uint32_t normalTextureIndex;
	};

	struct OtherPC
	{
		// ...
	};
}