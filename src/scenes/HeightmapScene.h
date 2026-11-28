#pragma once

#include "Scene.h"
#include "gameLogic/gameState/FSM.h"
#include "gameLogic/gameState/State/InGameState.h"
#include "gameLogic/gameState/State/PauseState.h"
#include "gameLogic/gameState/State/RestartState.h"
#include "gameLogic/gameState/State/FinishedState.h"
#include "graphics/Context.h"
#include "graphics/VulkanResourceFactory.h"
#include <GameObject.hpp>
#include <graphics/AssetManager.h>
#include <graphics/RenderQueue.h>
#include <glm/vec3.hpp>

#include "graphics/ui/Container.h"
#include "graphics/ui/Text.h"
#include "graphics/ui/UIElement.h"

namespace ROTs
{
	struct EffectTemplate;
	struct Material;
}
namespace pUtils
{
	struct MappableBuffer;
	struct SampledImage;
}
namespace pUBO
{
	struct GlobalUBO;
}

class HeightmapScene : public Scene
{
public:
	HeightmapScene(Context& context, VulkanResourceFactory& factory);
	~HeightmapScene() override
	{
		if(m_context.GetDevice())
		{
			m_context.GetDevice().waitIdle();
		}

		Shutdown();
		//m_physicsSystem.~PhysicsSystem();

		//delete m_activeCamera.get();
		//for(auto* camera : m_unusedCameras)
		//{
		//	delete camera;
		//}
	}

	void InitializeGPUResources(const vk::RenderPass& renderPass) override;
	void Update(double dt) override;
	void SwapCameras();
	void UpdateCameraRotation();
	void UpdateCameraMovement(double dt);
	void TogglePauseGame();
	void Draw(const DrawInfo& info) override;

	void Restart() override;

private:
	Context& m_context;
	VulkanResourceFactory& m_vulkanFactory;

	vk::UniqueSampler m_linearSampler;
	vk::UniqueDescriptorPool m_bindlessDescriptorPool;
	vk::DescriptorSet m_bindlessDescriptorSet;

	std::unique_ptr<AssetManager> m_assetManager;

	const Font m_font;

	bool m_isPaused = false;

	FSM m_finiteStateMachine;
	InGameState m_inGameState;
	PauseState m_pauseState;
	RestartState m_restartState;
	FinishedState m_finishedState;

private:
	//struct
	//{
	//	glm::mat4 worldMatrix;
	//	float uvScale;
	//	uint32_t diffuseTextureIndex;
	//	uint32_t normalTextureIndex;
	//} m_terrainConstants;

	//void CreatePipelineLayouts();
	//void CreatePipelines(vk::RenderPass);

	void CreateDescriptorSetLayouts();
	void CreateDescriptorPool();
	void AllocateDescriptorSets();

	struct
	{
		vk::UniqueDescriptorSetLayout Global;
		vk::UniqueDescriptorSetLayout BindlessTextures;
		vk::UniqueDescriptorSetLayout Terrain;
		vk::UniqueDescriptorSetLayout Hologram;
	} m_descriptorSetLayouts;

	struct
	{
		vk::DescriptorSet Global;
		//vk::DescriptorSet Terrain;
	} m_descriptorSets;

	struct
	{
		ROTs::EffectTemplate Terrain;
		ROTs::EffectTemplate Hologram;
	} m_pipelines;

	pUtils::MappableBuffer m_GlobalUBOBuffer;
	pUBO::GlobalUBO m_globalUBO;

private:
	vk::UniqueDescriptorPool m_descriptorPool;

	const std::unordered_map<std::string, std::string> texture_paths{
		{"sky", "./assets/textures/skybox.png"},
		{"terrain", "./assets/textures/grass.jpg"}};

	RenderQueue m_renderQueue{};

	struct
	{
		vk::DescriptorSet DescriptorSet;
		vk::UniqueDescriptorSetLayout DescriptorSetLayout;
		ROTs::EffectTemplate Effect;
		pUtils::SampledImage SampledImage;
		vk::Sampler Sampler;

		struct
		{
			glm::mat4 invViewProj;
		} PushConstant;
	} m_sky;

	ROTs::Material material1, material2, material3;

private:
	void Shutdown();

	GameObject& SpawnGameObject(
		ROTs::GeometryData* mesh = nullptr,
		ROTs::Material* material = nullptr,
		float uvScale = 1.0f,
		bool isDynamic = true,
		glm::vec3 initialPosition = glm::vec3{},
		bool isCheckpoint = false);
};