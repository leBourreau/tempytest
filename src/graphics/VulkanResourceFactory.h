#pragma once

#include <graphics/Context.h>
#include <graphics/Vertex.hpp>
#include <graphics/VulkanDef.h>

namespace ROTs
{
	struct EffectTemplate;
	struct Material;
	struct GeometryData;
}
namespace pUtils
{
	struct MappableBuffer;
	struct SampledImage;
	struct PipelineConfig;
	struct ShaderStageInfo;
	struct EffectCreationInfo;
}

class VulkanResourceFactory
{
private:
	Context& m_context;

public:
	VulkanResourceFactory(Context& context) :
		m_context(context)
	{
	}
	ROTs::GeometryData CreateGeometry(const std::vector<Vertex>&, const std::vector<uint32_t>&) const;
	pUtils::SampledImage LoadImageFromDisk(const char*) const;
	ROTs::EffectTemplate CreateEffectTemplate(const pUtils::EffectCreationInfo&) const;
	ROTs::Material CreateMaterial(ROTs::EffectTemplate*,
								  vk::DescriptorPool,
								  const std::vector<uint32_t>&,
								  const void* uboData = nullptr,
								  vk::DeviceSize uboSize = 0,
								  uint32_t materialSetIndex = 1) const;

	pUtils::MappableBuffer CreateMappableBuffer(vk::DeviceSize, vk::BufferUsageFlagBits) const;
};