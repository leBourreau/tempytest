#pragma once
#include <graphics/Context.h>
#include <graphics/TextureManager.h>
#include <graphics/VulkanDef.h>
#include <graphics/VulkanResourceFactory.h>
#include <memory>
#include <string>
#include <unordered_map>

namespace pUtils
{
	struct SampledImage;
}

namespace ROTs
{
	struct GeometryData;
}

class AssetManager
{
private:
	Context& m_context;
	TextureManager m_textureManager;
	VulkanResourceFactory& m_vulkanFactory;

	std::unordered_map<std::string, pUtils::SampledImage> m_cached_images;
	std::unordered_map<std::string, std::unique_ptr<ROTs::GeometryData>> m_cached_geometry;

	std::string NormalizePath(const std::string& path);

public:
	AssetManager(Context& context, vk::DescriptorSet& descriptorSet, VulkanResourceFactory& factory) :
		m_context{context},
		m_textureManager{context, descriptorSet},
		m_vulkanFactory{factory} {}

	~AssetManager() = default;

	uint32_t LoadTexture(const char* filepath, vk::Sampler sampler);

	ROTs::GeometryData* LoadGeometry(const char* filepath);
};