#pragma once
#include <GameObject.hpp>
#include <algorithm>
#include <graphics/RenderObjectTypes.hpp>
#include <graphics/VulkanDef.h>
#include <vector>

struct RenderCommand
{
	// Pointers to GPU assets
	const ROTs::GeometryData* mesh = nullptr;
	const ROTs::Material* material = nullptr;
	float cameraDistanceSq{0.0f};

	// Helper keys for sorting to minimize pipeline/material switches
	vk::Pipeline pipelineHandle = VK_NULL_HANDLE;
	vk::PipelineLayout layoutHandle = VK_NULL_HANDLE;

	std::function<void(vk::CommandBuffer, vk::PipelineLayout)> pushCallback;
};

class RenderQueue
{
protected:
private:
	std::vector<RenderCommand> m_opaqueQueue;
	std::vector<RenderCommand> m_transparentQueue;

public:
	void Clear()
	{
		m_opaqueQueue.clear();
		m_transparentQueue.clear();
	}

	void Submit(const RenderCommand& cmd, bool isTransparent = false)
	{
		if(isTransparent)
		{
			m_transparentQueue.push_back(std::move(cmd));
		}
		else
		{
			m_opaqueQueue.push_back(std::move(cmd));
		}
	}

	void SortAndFlush(vk::CommandBuffer commandBuffer, const vk::DescriptorSet& globalSet, const vk::DescriptorSet& bindlessSet)
	{
		std::sort(m_opaqueQueue.begin(), m_opaqueQueue.end(),
				  [](const auto& a, const auto& b)
				  {
					  if(a.pipelineHandle != b.pipelineHandle)
						  return a.pipelineHandle < b.pipelineHandle;
					  if(a.material != b.material)
						  return a.material < b.material;
					  return a.cameraDistanceSq < b.cameraDistanceSq;
				  });

		ExecuteQueue(commandBuffer, m_opaqueQueue, globalSet, bindlessSet);

		std::sort(m_transparentQueue.begin(), m_transparentQueue.end(),
				  [](const auto& a, const auto& b)
				  {
					  return a.cameraDistanceSq > b.cameraDistanceSq;
				  });

		ExecuteQueue(commandBuffer, m_transparentQueue, globalSet, bindlessSet);
	}

private:
	void ExecuteQueue(vk::CommandBuffer commandBuffer, const std::vector<RenderCommand>& queue, const vk::DescriptorSet& globalSet, const vk::DescriptorSet& bindlessSet)
	{
		vk::Pipeline lastPipeline = VK_NULL_HANDLE;
		vk::PipelineLayout lastLayout = VK_NULL_HANDLE;
		const ROTs::Material* lastMaterial = nullptr;

		for(const auto& cmd : queue)
		{
			if(cmd.pipelineHandle != lastPipeline)
			{
				commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics,
										   cmd.pipelineHandle);
				lastPipeline = cmd.pipelineHandle;
				lastLayout = cmd.layoutHandle;
				lastMaterial = nullptr;
			}

			if(cmd.material != lastMaterial)
			{
				std::array<vk::DescriptorSet, 3> descriptorSets = {
					globalSet,
					bindlessSet,
					cmd.material->descriptorSet};

				commandBuffer.bindDescriptorSets(
					vk::PipelineBindPoint::eGraphics,
					lastLayout,
					0,
					static_cast<uint32_t>(descriptorSets.size()),
					descriptorSets.data(),
					0, nullptr);

				lastMaterial = cmd.material;
			}

			/*struct PushConstant
			{
				glm::mat4 worldMatrix;
				float uvScale;
				uint32_t diffuseTextureIndex;
				uint32_t normalTextureIndex;
			} constants{
				cmd.worldMatrix,
				cmd.uvScale,
				cmd.material->diffuseTextureIndex,
				cmd.material->normalTextureIndex};

			commandBuffer.pushConstants(
				lastLayout,
				cmd.pushConstantsStages,
				0, sizeof(constants), &constants);*/

			if(cmd.pushCallback)
			{
				cmd.pushCallback(commandBuffer, lastLayout);
			}

			commandBuffer.bindVertexBuffers(0, {*cmd.mesh->vertexBuffer.buffer}, {0});
			commandBuffer.bindIndexBuffer(*cmd.mesh->indexBuffer.buffer, 0, vk::IndexType::eUint32);
			commandBuffer.drawIndexed(cmd.mesh->indexCount, 1, 0, 0, 0);
		}
	}
};