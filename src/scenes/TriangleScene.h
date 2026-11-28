#pragma once

#include "Context.h"
#include "Scene.h"

class TriangleScene : public Scene
{
public:
	TriangleScene(Context&);

	void Draw(const DrawInfo&) override;

private:
	void CreateVertexBuffer();
	void CreatePipelineLayout();
	void CreatePipeline(vk::RenderPass);

	Context& m_context;
	vk::UniqueBuffer m_vertexBuffer;
	vk::UniqueDeviceMemory m_vertexBufferMemory;

	vk::UniquePipelineLayout m_pipelineLayout;
	vk::UniquePipeline m_pipeline;
};
