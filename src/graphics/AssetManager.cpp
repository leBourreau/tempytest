#include "AssetManager.h"
#include "tinyGLTFLoader.hpp"
#include <filesystem>
#include <graphics/PipelineUtils.hpp>
#include <graphics/RenderObjectTypes.hpp>
#include <string>

inline std::string AssetManager::NormalizePath(const std::string& path)
{
	std::filesystem::path fsPath(path);
	return fsPath.lexically_normal().generic_string();
}

uint32_t AssetManager::LoadTexture(const char* filepath, vk::Sampler sampler)
{
	std::string key = NormalizePath(filepath);

	auto it = m_cached_images.find(key);
	if(it == m_cached_images.end())
	{
		pUtils::SampledImage image = m_vulkanFactory.LoadImageFromDisk(key.c_str());
		auto [insertedIt, success] = m_cached_images.emplace(key, std::move(image));
		it = insertedIt;
	}

	return m_textureManager.RegisterTexture(it->second.imageView.get(), sampler);
}

ROTs::GeometryData* AssetManager::LoadGeometry(const char* filepath)
{
	std::string key = NormalizePath(filepath);

	auto it = m_cached_geometry.find(key);
	if(it == m_cached_geometry.end())
	{
		std::vector<Vertex> vertices{};
		std::vector<uint32_t> indices{};

		LoadGLTFModel(key, vertices, indices);
		auto newGeometry = std::make_unique<ROTs::GeometryData>(m_vulkanFactory.CreateGeometry(vertices, indices));

		auto [insertedIt, success] = m_cached_geometry.emplace(key, std::move(newGeometry));
		it = insertedIt;
	}

	return it->second.get();
}
