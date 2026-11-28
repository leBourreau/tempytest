#pragma once

#include "Context.h"
#include "Scene.h"
#include "ui/UIRenderer.h"

class Renderer
{
public:
	Renderer(Context&);
	Renderer(Renderer&&) = delete;

	Renderer& operator=(Renderer&&) = delete;

	void SetScene(std::shared_ptr<Scene>);
	void SetUIRenderer(std::shared_ptr<UIRenderer>);

	void Draw();
	void BeginFrame();
	void EndFrame();

	vk::RenderPass GetRenderPass() { return *m_renderPass; }

private:
	struct PerFrameInfo
	{
		vk::UniqueFence doneFence;
		vk::UniqueCommandBuffer commandBuffer;
		//TODO: Descriptor pool
	};

	struct SWAPCHAIN_SEMAPAIR
	{
		vk::UniqueSemaphore imageAcquireSema;
		vk::UniqueSemaphore renderCompleteSema;
	};

	void CreatePerFrameInfo();
	void CreateDepthbuffer();
	void CreateRenderPass();
	void CreateFramebuffers();

	Context& m_context;

	vk::UniqueImage m_depthbufferImage;
	vk::UniqueDeviceMemory m_depthbufferImageMemory;
	vk::UniqueImageView m_depthbufferImageView;

	vk::UniqueRenderPass m_renderPass;
	std::vector<vk::UniqueFramebuffer> m_framebuffers;

	std::array<SWAPCHAIN_SEMAPAIR, 5> m_swapChainSemaPairs;
	int m_currentSwapChainSemaPair = 0;

	std::array<PerFrameInfo, 2> m_perFrameInfos;
	int m_currentFrameIndex = 0;
	uint32_t m_currentSwapChainImageIndex = -1;

	std::shared_ptr<Scene> m_scene;
	std::shared_ptr<UIRenderer> m_ui;
};
