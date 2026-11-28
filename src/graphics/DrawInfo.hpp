#pragma once
#include "VulkanDef.h"

struct DrawInfo
{
	vk::CommandBuffer commandBuffer;
	vk::RenderPass renderPass;
};