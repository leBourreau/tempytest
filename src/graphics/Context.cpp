#include "graphics/Context.h"
#include <cstdio>

void Context::CreateInstance()
{
	const char* layers[] = {"VK_LAYER_KHRONOS_validation"};

	const char* extensions[] = {
		vk::KHRSurfaceExtensionName,
#ifdef WIN32
		vk::KHRWin32SurfaceExtensionName,
#endif
#ifdef __APPLE__
		vk::EXTMetalSurfaceExtensionName,
		vk::KHRPortabilityEnumerationExtensionName,
#endif
		vk::EXTDebugUtilsExtensionName};

	auto appInfo = vk::ApplicationInfo{};
	appInfo.apiVersion = vk::ApiVersion13;

	auto instanceCreateInfo = vk::InstanceCreateInfo{};
	instanceCreateInfo.setPApplicationInfo(&appInfo);
	instanceCreateInfo.setPEnabledLayerNames(layers);
	instanceCreateInfo.setPEnabledExtensionNames(extensions);
#ifdef __APPLE__
	instanceCreateInfo.setFlags(vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR);
#endif

	m_instance = vk::createInstanceUnique(instanceCreateInfo);
}

void Context::CreateDevice()
{
	constexpr uint32_t queueFamilyIndex = 0;

	auto physicalDevices = m_instance->enumeratePhysicalDevices();
	assert(!physicalDevices.empty());
	m_physicalDevice = physicalDevices[0];

	const char* extensions[] = {
		vk::KHRSwapchainExtensionName};

	float queuePriorities[] = {1.0f};

	auto deviceQueueCreateInfo = vk::DeviceQueueCreateInfo{};
	deviceQueueCreateInfo.setQueueFamilyIndex(queueFamilyIndex);
	deviceQueueCreateInfo.setQueueCount(1);
	deviceQueueCreateInfo.setPQueuePriorities(queuePriorities);

	vk::PhysicalDeviceVulkan12Features vulkan12Features{};
	vulkan12Features.runtimeDescriptorArray = vk::True;
	vulkan12Features.descriptorBindingPartiallyBound = vk::True;
	vulkan12Features.descriptorBindingVariableDescriptorCount = vk::True;
	vulkan12Features.descriptorBindingSampledImageUpdateAfterBind = vk::True;
	vulkan12Features.shaderSampledImageArrayNonUniformIndexing = vk::True;

	auto deviceCreateInfo = vk::DeviceCreateInfo{};
	deviceCreateInfo.setPEnabledExtensionNames(extensions);
	deviceCreateInfo.setQueueCreateInfos({deviceQueueCreateInfo});
	deviceCreateInfo.pNext = &vulkan12Features;
	m_device = m_physicalDevice.createDeviceUnique(deviceCreateInfo);

	m_memoryProperties = m_physicalDevice.getMemoryProperties();

	m_queue = m_device->getQueue(queueFamilyIndex, 0);

	{
		auto commandPoolCreateInfo = vk::CommandPoolCreateInfo{};
		commandPoolCreateInfo.setQueueFamilyIndex(queueFamilyIndex);
		commandPoolCreateInfo.setFlags(vk::CommandPoolCreateFlagBits::eResetCommandBuffer);
		m_commandPool = m_device->createCommandPoolUnique(commandPoolCreateInfo);
	}
}

void Context::CreateSwapChain()
{
	assert(m_surface);

	auto surfaceCaps = m_physicalDevice.getSurfaceCapabilitiesKHR(*m_surface);
	m_surfaceExtents = surfaceCaps.currentExtent;

	auto swapChainCreateInfo = vk::SwapchainCreateInfoKHR{};
	swapChainCreateInfo.setSurface(*m_surface);
	swapChainCreateInfo.setMinImageCount(2);
	swapChainCreateInfo.setImageFormat(m_swapChainImageFormat);
	swapChainCreateInfo.setImageColorSpace(vk::ColorSpaceKHR::eSrgbNonlinear);
	swapChainCreateInfo.setImageExtent(m_surfaceExtents);
	swapChainCreateInfo.setImageUsage(vk::ImageUsageFlagBits::eColorAttachment);
	swapChainCreateInfo.setPreTransform(vk::SurfaceTransformFlagBitsKHR::eIdentity);
	swapChainCreateInfo.setImageArrayLayers(1);
	swapChainCreateInfo.setImageSharingMode(vk::SharingMode::eExclusive);
	swapChainCreateInfo.setPresentMode(vk::PresentModeKHR::eFifo);
	swapChainCreateInfo.setClipped(vk::True);
	swapChainCreateInfo.setCompositeAlpha(vk::CompositeAlphaFlagBitsKHR::eOpaque);

	m_swapChain = m_device->createSwapchainKHRUnique(swapChainCreateInfo);

	m_swapChainImages = m_device->getSwapchainImagesKHR(*m_swapChain);
	for(auto& swapChainImage : m_swapChainImages)
	{
		TransitionColorImage(swapChainImage, vk::ImageLayout::eUndefined, vk::ImageLayout::ePresentSrcKHR);
	}

	CreateSwapChainImageViews();

	m_swapChainValid = true;
}

void Context::CreateSwapChainImageViews()
{
	for(const auto& image : m_swapChainImages)
	{
		auto imageViewCreateInfo = vk::ImageViewCreateInfo{};
		imageViewCreateInfo.setFormat(m_swapChainImageFormat);
		imageViewCreateInfo.setViewType(vk::ImageViewType::e2D);
		imageViewCreateInfo.image = image;
		imageViewCreateInfo.setComponents(
			{vk::ComponentSwizzle::eR, vk::ComponentSwizzle::eG,
			 vk::ComponentSwizzle::eB, vk::ComponentSwizzle::eA});
		imageViewCreateInfo.setSubresourceRange({vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1});

		auto imageView = m_device->createImageViewUnique(imageViewCreateInfo);
		m_swapChainImageViews.push_back(std::move(imageView));
	}
}

void Context::TransitionColorImage(vk::Image image, vk::ImageLayout srcImageLayout, vk::ImageLayout dstImageLayout) const
{
	auto commandBufferAllocateInfo = vk::CommandBufferAllocateInfo{};
	commandBufferAllocateInfo.setCommandPool(*m_commandPool);
	commandBufferAllocateInfo.setCommandBufferCount(1);
	commandBufferAllocateInfo.setLevel(vk::CommandBufferLevel::ePrimary);
	auto commandBuffers = m_device->allocateCommandBuffersUnique(commandBufferAllocateInfo);

	auto commandBuffer = *commandBuffers[0];

	auto imageMemoryBarrier = vk::ImageMemoryBarrier{};
	imageMemoryBarrier.setImage(image);
	imageMemoryBarrier.setOldLayout(srcImageLayout);
	imageMemoryBarrier.setNewLayout(dstImageLayout);
	imageMemoryBarrier.setSrcQueueFamilyIndex(vk::QueueFamilyIgnored);
	imageMemoryBarrier.setDstQueueFamilyIndex(vk::QueueFamilyIgnored);
	imageMemoryBarrier.setSubresourceRange({vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1});

	auto commandBufferBeginInfo = vk::CommandBufferBeginInfo{};
	commandBufferBeginInfo.setFlags(vk::CommandBufferUsageFlagBits::eOneTimeSubmit);

	commandBuffer.begin(commandBufferBeginInfo);
	commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe, vk::PipelineStageFlagBits::eBottomOfPipe,
								  {}, {}, {}, {imageMemoryBarrier});
	commandBuffer.end();

	vk::SubmitInfo submitInfo = {};
	submitInfo.setCommandBuffers({commandBuffer});
	m_queue.submit(submitInfo);
	m_queue.waitIdle();
}

uint32_t Context::GetMemoryTypeIndex(uint32_t deviceRequirements, vk::MemoryPropertyFlags hostRequirements) const
{
	for(uint32_t i = 0; i < VK_MAX_MEMORY_TYPES; i++)
	{
		if(deviceRequirements & 1 << i)
		{
			const auto& memoryType = m_memoryProperties.memoryTypes[i];
			if((memoryType.propertyFlags & hostRequirements) == hostRequirements)
			{
				return i;
			}
		}
	}
	return -1;
}

// TOOD : move this to a shader manager (maybe)
vk::UniqueShaderModule Context::CreateShaderModuleFromFile(const char* modulePath) const
{
	FILE* inputStream = fopen(modulePath, "rb");
	assert(inputStream);
	fseek(inputStream, 0, SEEK_END);
	uint64_t shaderLength = ftell(inputStream);
	fseek(inputStream, 0, SEEK_SET);
	assert((shaderLength & 0x03) == 0);

	std::vector<uint32_t> shader(shaderLength / 4);
	uint64_t read = fread(shader.data(), 1, shaderLength, inputStream);
	assert(read == shaderLength);

	fclose(inputStream);

	auto shaderModuleCreateInfo = vk::ShaderModuleCreateInfo{};
	shaderModuleCreateInfo.codeSize = shaderLength;
	shaderModuleCreateInfo.pCode = shader.data();
	return m_device->createShaderModuleUnique(shaderModuleCreateInfo);
}
