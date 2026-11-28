#pragma once

#include <graphics/PipelineUtils.hpp>
#include <graphics/RenderObjectTypes.hpp>
#include <graphics/VulkanResourceFactory.h>
#include <stb_image.h>

pUtils::MappableBuffer VulkanResourceFactory::CreateMappableBuffer(vk::DeviceSize size, vk::BufferUsageFlagBits usageFlags) const
{
	pUtils::MappableBuffer result{};

	auto bufferCreateInfo = vk::BufferCreateInfo{};
	bufferCreateInfo.setSize(size);
	bufferCreateInfo.setUsage(usageFlags);
	result.buffer = m_context.GetDevice().createBufferUnique(bufferCreateInfo);

	auto memReqs = m_context.GetDevice().getBufferMemoryRequirements(*result.buffer);

	uint32_t memoryTypeIndex = m_context.GetMemoryTypeIndex(memReqs.memoryTypeBits,
															vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eDeviceLocal);
	assert(memoryTypeIndex != -1);

	auto memoryAllocateInfo = vk::MemoryAllocateInfo{};
	memoryAllocateInfo.setAllocationSize(memReqs.size);
	memoryAllocateInfo.setMemoryTypeIndex(memoryTypeIndex);
	result.memory = m_context.GetDevice().allocateMemoryUnique(memoryAllocateInfo);

	m_context.GetDevice().bindBufferMemory(*result.buffer, *result.memory, {});

	return result;
}

ROTs::GeometryData VulkanResourceFactory::CreateGeometry(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices) const
{
	ROTs::GeometryData result{};

	result.vertexBuffer = CreateMappableBuffer(sizeof(Vertex) * vertices.size(),
											   vk::BufferUsageFlagBits::eVertexBuffer);

	{
		auto bufferPtr = m_context.GetDevice().mapMemory(*result.vertexBuffer.memory, {}, vk::WholeSize);
		memcpy(bufferPtr, vertices.data(), sizeof(Vertex) * vertices.size());
		m_context.GetDevice().unmapMemory(*result.vertexBuffer.memory);
	}

	result.indexBuffer = CreateMappableBuffer(sizeof(uint32_t) * indices.size(),
											  vk::BufferUsageFlagBits::eIndexBuffer);

	{
		auto bufferPtr = m_context.GetDevice().mapMemory(*result.indexBuffer.memory, {}, vk::WholeSize);
		memcpy(bufferPtr, indices.data(), sizeof(uint32_t) * indices.size());
		m_context.GetDevice().unmapMemory(*result.indexBuffer.memory);
	}

	result.indexCount = indices.size();

	result.localAABB = Culling::ComputeLocalAABB(vertices);

	return result;
}

pUtils::SampledImage VulkanResourceFactory::LoadImageFromDisk(const char* imagePath) const
{
	int width = 0, height = 0, components = 0;
	stbi_uc* image = stbi_load(imagePath, &width, &height, &components, 4);
	if(!image)
	{
		printf("Failed to load image: %s.\r\n", stbi_failure_reason());
		//return {};
		image = stbi_load(IMAGE_NOT_FOUND, &width, &height, &components, 4);
		assert(image && "fallback texture not found!");
	}

	pUtils::SampledImage result = {};

	{
		auto imageCreateInfo = vk::ImageCreateInfo{};
		imageCreateInfo.setImageType(vk::ImageType::e2D);
		imageCreateInfo.setFormat(vk::Format::eR8G8B8A8Unorm);
		imageCreateInfo.extent.setWidth(width);
		imageCreateInfo.extent.setHeight(height);
		imageCreateInfo.extent.setDepth(1);
		imageCreateInfo.setMipLevels(1);
		imageCreateInfo.setArrayLayers(1);
		imageCreateInfo.setSamples(vk::SampleCountFlagBits::e1);
		imageCreateInfo.setUsage(vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst);
		result.image = m_context.GetDevice().createImageUnique(imageCreateInfo);
	}

	{
		auto memoryReqs = m_context.GetDevice().getImageMemoryRequirements(*result.image);

		uint32_t memoryTypeIndex = m_context.GetMemoryTypeIndex(memoryReqs.memoryTypeBits,
																vk::MemoryPropertyFlagBits::eDeviceLocal);
		assert(memoryTypeIndex != -1);

		auto memoryAllocateInfo = vk::MemoryAllocateInfo{};
		memoryAllocateInfo.setAllocationSize(memoryReqs.size);
		memoryAllocateInfo.setMemoryTypeIndex(memoryTypeIndex);
		result.memory = m_context.GetDevice().allocateMemoryUnique(memoryAllocateInfo);
	}

	m_context.GetDevice().bindImageMemory(*result.image, *result.memory, 0);

	{
		auto imageViewCreateInfo = vk::ImageViewCreateInfo{};
		imageViewCreateInfo.setFormat(vk::Format::eR8G8B8A8Unorm);
		imageViewCreateInfo.setViewType(vk::ImageViewType::e2D);
		imageViewCreateInfo.setImage(*result.image);
		imageViewCreateInfo.setComponents(
			{vk::ComponentSwizzle::eR, vk::ComponentSwizzle::eG,
			 vk::ComponentSwizzle::eB, vk::ComponentSwizzle::eA});
		imageViewCreateInfo.setSubresourceRange({vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1});

		result.imageView = m_context.GetDevice().createImageViewUnique(imageViewCreateInfo);
	}

	vk::DeviceSize imageSize = width * height * sizeof(uint32_t);
	auto fillBuffer = CreateMappableBuffer(imageSize, vk::BufferUsageFlagBits::eTransferSrc);

	{
		auto bufferPtr = m_context.GetDevice().mapMemory(*fillBuffer.memory, {}, vk::WholeSize);
		memcpy(bufferPtr, image, imageSize);
		m_context.GetDevice().unmapMemory(*fillBuffer.memory);
	}

	m_context.TransitionColorImage(*result.image, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal);

	{
		auto commandBufferAllocateInfo = vk::CommandBufferAllocateInfo{};
		commandBufferAllocateInfo.setCommandPool(m_context.GetCommandPool());
		commandBufferAllocateInfo.setCommandBufferCount(1);
		commandBufferAllocateInfo.setLevel(vk::CommandBufferLevel::ePrimary);
		auto commandBuffers = m_context.GetDevice().allocateCommandBuffersUnique(commandBufferAllocateInfo);

		auto commandBuffer = *commandBuffers[0];

		auto commandBufferBeginInfo = vk::CommandBufferBeginInfo{};
		commandBufferBeginInfo.setFlags(vk::CommandBufferUsageFlagBits::eOneTimeSubmit);

		auto bufferImageCopy = vk::BufferImageCopy{};
		bufferImageCopy.setBufferRowLength(width);
		bufferImageCopy.setImageSubresource({vk::ImageAspectFlagBits::eColor, 0, 0, 1});
		bufferImageCopy.imageExtent.setWidth(width);
		bufferImageCopy.imageExtent.setHeight(height);
		bufferImageCopy.imageExtent.setDepth(1);

		commandBuffer.begin(commandBufferBeginInfo);
		commandBuffer.copyBufferToImage(*fillBuffer.buffer, *result.image, vk::ImageLayout::eTransferDstOptimal,
										{bufferImageCopy});
		commandBuffer.end();

		vk::SubmitInfo submitInfo = {};
		submitInfo.setCommandBuffers({commandBuffer});
		m_context.GetQueue().submit(submitInfo);
		m_context.GetQueue().waitIdle();
	}

	m_context.TransitionColorImage(*result.image, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal);

	stbi_image_free(image);

	return result;
}

ROTs::EffectTemplate VulkanResourceFactory::CreateEffectTemplate(const pUtils::EffectCreationInfo& info) const
{
	ROTs::EffectTemplate result{};
	result.descriptorSetlayouts = info.descriptorSetlayouts;

	for(size_t i = 0; i < info.descriptorSetlayouts.size(); ++i)
	{
		if(info.descriptorSetlayouts[i] == VK_NULL_HANDLE)
		{
			throw std::runtime_error("CRITICAL: Descriptor set layout at index " + std::to_string(i) + " is VK_NULL_HANDLE!");
		}
	}

	{
		vk::PipelineLayoutCreateInfo pipelineLayoutCreateInfo{};
		pipelineLayoutCreateInfo.setLayoutCount = static_cast<uint32_t>(info.descriptorSetlayouts.size());
		pipelineLayoutCreateInfo.pSetLayouts = info.descriptorSetlayouts.data();

		vk::PushConstantRange pushConstantRange{};
		if(info.pushConstantSize > 0)
		{
			pushConstantRange.size = info.pushConstantSize;
			pushConstantRange.stageFlags = info.pushConstantStages;
			pushConstantRange.offset = 0;

			pipelineLayoutCreateInfo.setPushConstantRangeCount(1);
			pipelineLayoutCreateInfo.setPushConstantRanges({pushConstantRange});
		}
		else
		{
			pipelineLayoutCreateInfo.setPushConstantRangeCount(0);
		}
		result.layout = m_context.GetDevice().createPipelineLayoutUnique(pipelineLayoutCreateInfo);
	}

	{
		std::vector<vk::UniqueShaderModule> shaderModules;
		std::vector<vk::PipelineShaderStageCreateInfo> shaderStages;

		for(const auto& ssi : info.stages)
		{
			shaderModules.push_back(m_context.CreateShaderModuleFromFile(ssi.filepath));

			shaderStages.push_back(vk::PipelineShaderStageCreateInfo{
				{},
				ssi.usage,
				*shaderModules.back(),
				"main"});
		}

		auto vertexInputState = vk::PipelineVertexInputStateCreateInfo{};
		if(info.vertexBindingDescription.has_value())
		{
			vertexInputState.setVertexAttributeDescriptions(info.vertexAttributeDescriptions);
			vertexInputState.setVertexBindingDescriptions(info.vertexBindingDescription.value());
		}
		else
		{
			vertexInputState.setVertexAttributeDescriptions(nullptr);
			vertexInputState.setVertexBindingDescriptions(nullptr);
		}

		auto inputAssemblyState = vk::PipelineInputAssemblyStateCreateInfo{};
		inputAssemblyState.setTopology(vk::PrimitiveTopology::eTriangleList);
		inputAssemblyState.setPrimitiveRestartEnable(vk::False);

		auto rasterizationState = vk::PipelineRasterizationStateCreateInfo{};
		rasterizationState.setLineWidth(1.0f);
		rasterizationState.setCullMode(info.config.cullMode);
		rasterizationState.setDepthClampEnable(vk::False);
		rasterizationState.setRasterizerDiscardEnable(vk::False);
		rasterizationState.setPolygonMode(info.config.polygonMode);
		rasterizationState.setFrontFace(info.config.frontFace);

		auto viewportState = vk::PipelineViewportStateCreateInfo{};
		viewportState.viewportCount = 1;
		viewportState.scissorCount = 1;

		auto depthStencilState = vk::PipelineDepthStencilStateCreateInfo{};
		depthStencilState.setDepthWriteEnable(info.config.depthWriteEnable);
		depthStencilState.setDepthTestEnable(info.config.depthTestEnable);
		depthStencilState.setDepthCompareOp(info.config.depthCompareOp);
		depthStencilState.setStencilTestEnable(vk::False);

		auto colorAttachmentBlendState = vk::PipelineColorBlendAttachmentState{};
		colorAttachmentBlendState.colorWriteMask = info.config.colorWriteMask;
		colorAttachmentBlendState.blendEnable = info.config.blendEnable ? vk::True : vk::False;
		if(info.config.blendEnable)
		{
			colorAttachmentBlendState.setSrcColorBlendFactor(vk::BlendFactor::eSrcAlpha);
			colorAttachmentBlendState.setDstColorBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha);
			colorAttachmentBlendState.setColorBlendOp(vk::BlendOp::eAdd);
			colorAttachmentBlendState.setSrcAlphaBlendFactor(vk::BlendFactor::eOne);
			colorAttachmentBlendState.setDstAlphaBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha);
			colorAttachmentBlendState.setAlphaBlendOp(vk::BlendOp::eAdd);
		}

		std::array<vk::PipelineColorBlendAttachmentState, 1> colorAttachmentBlendStates = {colorAttachmentBlendState};
		auto colorBlendState = vk::PipelineColorBlendStateCreateInfo{};
		colorBlendState.setAttachments(colorAttachmentBlendStates);

		std::array<vk::DynamicState, 2> dynamicStates = {vk::DynamicState::eViewport, vk::DynamicState::eScissor};
		auto dynamicState = vk::PipelineDynamicStateCreateInfo{};
		dynamicState.setDynamicStates(dynamicStates);

		auto multisampleState = vk::PipelineMultisampleStateCreateInfo{};
		multisampleState.setSampleShadingEnable(vk::False);
		multisampleState.rasterizationSamples = vk::SampleCountFlagBits::e1;

		vk::GraphicsPipelineCreateInfo createInfo = {};
		createInfo.setStages(shaderStages);
		createInfo.setRenderPass(info.renderPass);
		createInfo.setLayout(*result.layout);
		createInfo.setPVertexInputState(&vertexInputState);
		createInfo.setPInputAssemblyState(&inputAssemblyState);
		createInfo.setPRasterizationState(&rasterizationState);
		createInfo.setPDepthStencilState(&depthStencilState);
		createInfo.setPViewportState(&viewportState);
		createInfo.setPDynamicState(&dynamicState);
		createInfo.setPColorBlendState(&colorBlendState);
		createInfo.setPMultisampleState(&multisampleState);

		auto pip = m_context.GetDevice().createGraphicsPipelineUnique({}, createInfo);
		result.pipeline = std::move(pip.value);
	}

	return result;
}

ROTs::Material VulkanResourceFactory::CreateMaterial(ROTs::EffectTemplate* effect,
													 vk::DescriptorPool descriptorPool,
													 const std::vector<uint32_t>& textureIndices,
													 const void* uboData,
													 vk::DeviceSize uboSize,
													 uint32_t materialSetIndex) const
{
	ROTs::Material material{};
	material.effectTemplate = effect;
	material.diffuseTextureIndex = textureIndices[0];
	material.normalTextureIndex = textureIndices[1];

	// 1. Allocate Descriptor Set for the Material (Assuming Set 1 is the material layout)
	if(effect->descriptorSetlayouts.size() > materialSetIndex)
	{
		vk::DescriptorSetAllocateInfo allocInfo{};
		allocInfo.descriptorPool = descriptorPool;
		allocInfo.descriptorSetCount = 1;
		allocInfo.pSetLayouts = &effect->descriptorSetlayouts[materialSetIndex];

		material.descriptorSet = m_context.GetDevice().allocateDescriptorSets(allocInfo)[0];
	}
	else
	{
		throw std::runtime_error("EffectTemplate does not have a descriptor set layout at the specified material index!");
	}

	// 2. Create optional Material UBO if size is requested
	if(uboSize > 0)
	{
		material.materialUBOBuffer = CreateMappableBuffer(uboSize, vk::BufferUsageFlagBits::eUniformBuffer);

		if(uboData)
		{
			void* mappedData = m_context.GetDevice().mapMemory(*material.materialUBOBuffer.memory, 0, uboSize);
			std::memcpy(mappedData, uboData, uboSize);
			m_context.GetDevice().unmapMemory(*material.materialUBOBuffer.memory);
		}

		vk::DescriptorBufferInfo bufferInfo{};
		vk::WriteDescriptorSet uboWrite;

		bufferInfo.buffer = *material.materialUBOBuffer.buffer;
		bufferInfo.offset = 0;
		bufferInfo.range = uboSize;

		uboWrite.dstSet = material.descriptorSet;
		uboWrite.dstBinding = 0;
		uboWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
		uboWrite.descriptorCount = 1;
		uboWrite.pBufferInfo = &bufferInfo;

		m_context.GetDevice().updateDescriptorSets(1, &uboWrite, 0, nullptr);
	}

	return material;
}
