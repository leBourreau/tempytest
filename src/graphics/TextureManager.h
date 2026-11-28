#pragma once
#include <graphics/Context.h>
#include <graphics/VulkanDef.h>
#include <unordered_map>

class TextureManager
{
private:
	uint32_t m_nextTextureIndex = 0;
	vk::DescriptorSet m_globalBindlessDescriptorSet;
	Context& m_context;

	std::unordered_map<VkImageView, uint32_t> m_cached_textures;

public:
	TextureManager(Context& context, vk::DescriptorSet& globalBindlessSet) :
		m_context(context),
		m_globalBindlessDescriptorSet(globalBindlessSet)
	{}
	TextureManager(const TextureManager& autre) :
		m_context(autre.m_context),
		m_cached_textures(autre.m_cached_textures),
		m_globalBindlessDescriptorSet(autre.m_globalBindlessDescriptorSet),
		m_nextTextureIndex(autre.m_nextTextureIndex)
	{}

	uint32_t RegisterTexture(vk::ImageView imageView, vk::Sampler sampler)
	{
		auto it = m_cached_textures.find(imageView);
		if(it == m_cached_textures.end())
		{
			assert(m_nextTextureIndex < MAX_BINDLESS_TEXTURES && "Bindless texture array overflow!");

			uint32_t textureIndex = m_nextTextureIndex++;

			vk::DescriptorImageInfo imageInfo{};
			imageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
			imageInfo.imageView = imageView;
			imageInfo.sampler = sampler;

			vk::WriteDescriptorSet write{};
			write.dstSet = m_globalBindlessDescriptorSet; // The single global set
			write.dstBinding = 0;						  // Array binding slot
			write.dstArrayElement = textureIndex;		  // <--- The specific slot in the array!
			write.descriptorType = vk::DescriptorType::eCombinedImageSampler;
			write.descriptorCount = 1;
			write.pImageInfo = &imageInfo;

			m_context.GetDevice().updateDescriptorSets(1, &write, 0, nullptr);

			auto [insertedIt, success] = m_cached_textures.emplace(imageView, std::move(textureIndex));
			it = insertedIt;
		}

		return it->second;
	}
};
