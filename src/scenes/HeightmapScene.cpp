#include "HeightmapScene.h"
#include "inputs/InputHandler.h"
#include <Info.h>
#include <camera/FlyCamera.hpp>
#include <camera/OrbitCamera.hpp>
#include <glm/glm.hpp>
#include <graphics/Fustrum.hpp>
#include <graphics/PipelineUtils.hpp>
#include <graphics/RenderObjectTypes.hpp>
#include <utility>

HeightmapScene::HeightmapScene(Context& context, VulkanResourceFactory& factory) :
	m_context(context),
	m_font("./assets/fonts/atlas.png", "./assets/fonts/atlas.json"),
	m_vulkanFactory(factory),
	m_inGameState{this},
	m_pauseState{this},
	m_restartState{this},
	m_finishedState{this}
{


	m_inGameState.m_uiElems.push_back(std::make_unique<Text>(context, m_font,
		Color{255, 255, 255},
		"Course aux courses\nUp, Down, Left, Right arrows: move   Mouse: look\nEsc: release cursor\nSpacebar: pause\nO: Static respawn\nP: Dynamic respawn",
		glm::vec2{24.0f, 48.0f}, 28,
		factory));
	
	m_pauseState.m_uiElems.push_back(std::make_unique<Container>(context,
										Color{255, 0, 0},
										glm::vec2{512.0f, 384.0f},
										glm::vec2{400.0f, 200.0f},
										Text(
											context,
											m_font,
											{255, 255, 255},
											"Pause\nRecommencer (R)\nQuitter (Q)",
											{-150, -20},
											36,
											factory),
										factory,
										20.0f));

	m_finishedState.m_uiElems.push_back(std::make_unique<Container>(context,
																 Color{255, 0, 0},
																 glm::vec2{512.0f, 384.0f},
																 glm::vec2{400.0f, 200.0f},
																 Text(
																	 context,
																	 m_font,
																	 {255, 255, 255},
																	 "Partie Finie !\nRecommencer (R)\nQuitter (Q)",
																	 {-150, -20},
																	 36,
																	 factory),
																 factory,
																 20.0f));

	m_finiteStateMachine.AddInitialTransition(&m_inGameState);
	m_finiteStateMachine.AddTransition(m_inGameState, m_pauseState, [&] 
		{ 
			return m_isPaused;
		});

	m_finiteStateMachine.AddTransition(m_pauseState, m_inGameState,[&]
		{ 
			return !m_isPaused; 
		});


	m_finiteStateMachine.AddTransition(m_pauseState, m_restartState, [&]
		{
			auto& inputHandler = InputHandler::get();
			return (inputHandler.GetKey(GLFW_KEY_R).WasPressedThisFrame());
		});

	m_finiteStateMachine.AddTransition(m_restartState, m_inGameState, [&]
		{
			return true;
		});


	m_finiteStateMachine.AddTransition(m_inGameState, m_finishedState, [&]
		{
			return (m_physics.GetNbCheckpoint_restant() == 0);
		});

	m_finiteStateMachine.AddTransition(m_finishedState, m_restartState, [&]
		{
			auto& inputHandler = InputHandler::get();
			return (inputHandler.GetKey(GLFW_KEY_R).WasPressedThisFrame());
		});

	AddCamera(
		std::make_shared<FlyCamera>(
			FlyCamera{glm::vec3{-5, -1.5f, 0}, glm::vec3{0, 1, 0}}));

	AddCamera(
		std::make_shared<OrbitCamera>(
			OrbitCamera{glm::vec3{0, 0, 0}, 4.0f, glm::vec3{0, 1, 0}}));

	m_linearSampler = m_context.GetDevice().createSamplerUnique(vk::SamplerCreateInfo{
		{},								 // flags
		vk::Filter::eLinear,			 // magFilter
		vk::Filter::eLinear,			 // minFilter
		vk::SamplerMipmapMode::eLinear,	 // mipmapMode
		vk::SamplerAddressMode::eRepeat, // addressModeU
		vk::SamplerAddressMode::eRepeat, // addressModeV
		vk::SamplerAddressMode::eRepeat, // addressModeW
		0.0f,							 // mipLodBias
		vk::False,						 // anisotropyEnable
		1.0f,							 // maxAnisotropy
		vk::False,						 // compareEnable
		vk::CompareOp::eNever,			 // compareOp
		0.0f,							 // minLod
		vk::LodClampNone				 // maxLod
	});
}

void HeightmapScene::UpdateCameraMovement(double dt)
{
	auto& inputHandler = InputHandler::get();

	if(inputHandler.GetKey(GLFW_KEY_W).IsPressed())
	{
		glm::vec3 direction{0.0f, 0.0f, -1.0f};
		m_activeCamera->Translate(direction, dt);
	}

	if(inputHandler.GetKey(GLFW_KEY_S).IsPressed())
	{
		glm::vec3 direction{0.0f, 0.0f, 1.0f};
		m_activeCamera->Translate(direction, dt);
	}

	if(inputHandler.GetKey(GLFW_KEY_D).IsPressed())
	{
		glm::vec3 direction{1.0f, 0.0f, 0.0f};
		m_activeCamera->Translate(direction, dt);
	}

	if(inputHandler.GetKey(GLFW_KEY_A).IsPressed())
	{
		glm::vec3 direction{-1.0f, 0.0f, 0.0f};
		m_activeCamera->Translate(direction, dt);
	}

	if(inputHandler.GetKey(GLFW_KEY_M).IsPressed())
	{
		std::cout << m_activeCamera->m_transform.GetWorldForward().x << ", " << m_activeCamera->m_transform.GetWorldForward().y << ", " << m_activeCamera->m_transform.GetWorldForward().z << ", " << '\n';
	}
}

void HeightmapScene::TogglePauseGame()
{
	auto& inputHandler = InputHandler::get();
	if(inputHandler.GetKey(GLFW_KEY_SPACE).WasPressedThisFrame())
	{
		m_isPaused = !m_isPaused;
	}
}

void HeightmapScene::SwapCameras()
{
	std::abort();
	//auto& inputHandler = InputHandler::get();
	//if(inputHandler.GetKey(GLFW_KEY_SPACE).WasPressedThisFrame())
	//{
	//	std::swap(m_camera, m_unusedCameras[0]);
	//}
}

void HeightmapScene::UpdateCameraRotation()
{
	auto& inputHandler = InputHandler::get();
	auto dx = inputHandler.GetCurrentMouseX() - inputHandler.GetLastMouseX();
	auto dy = inputHandler.GetCurrentMouseY() - inputHandler.GetLastMouseY();
	m_activeCamera->Rotate(dx, dy);
}

void HeightmapScene::InitializeGPUResources(const vk::RenderPass& renderPass)
{
	// create buffers
	m_GlobalUBOBuffer = m_vulkanFactory.CreateMappableBuffer(
		sizeof(pUBO::GlobalUBO),
		vk::BufferUsageFlagBits::eUniformBuffer);

	// load textures
	//m_images[texture_paths.at("sky").data()] = factory.CreateTexture(texture_paths.at("sky").data());
	//m_images[texture_paths.at("terrain").data()] = factory.CreateTexture(texture_paths.at("terrain").data());

	//m_MaterialUBOBuffer = factory.CreateMappableBuffer(sizeof(phong_settings), vk::BufferUsageFlagBits::eUniformBuffer);
	//{
	//	auto bufferPtr = m_context.GetDevice().mapMemory(*m_MaterialUBOBuffer.memory, 0, sizeof(phong_settings));
	//	memcpy(bufferPtr, &phong_settings, sizeof(phong_settings));
	//	m_context.GetDevice().unmapMemory(*m_MaterialUBOBuffer.memory);
	//}

	// set up descriptor stuff
	CreateDescriptorPool();
	CreateDescriptorSetLayouts();
	AllocateDescriptorSets();

	//// --- Asset Manager --- ////
	m_assetManager = std::make_unique<AssetManager>(
		m_context,
		m_bindlessDescriptorSet,
		m_vulkanFactory);
	//// --- Asset Manager --- ////

	//// --- skydome --- ////
	{
		m_sky.Sampler = *m_linearSampler;
		m_sky.SampledImage = m_vulkanFactory.LoadImageFromDisk(texture_paths.at("sky").data());
		// sky write
		{
			vk::DescriptorImageInfo imageInfo{};
			imageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
			imageInfo.imageView = m_sky.SampledImage.imageView.get();
			imageInfo.sampler = m_sky.Sampler;

			vk::WriteDescriptorSet skyWrite{};
			skyWrite.dstSet = m_sky.DescriptorSet;
			skyWrite.dstBinding = 0;
			skyWrite.descriptorType = vk::DescriptorType::eCombinedImageSampler;
			skyWrite.descriptorCount = 1;
			skyWrite.pImageInfo = &imageInfo;

			m_context.GetDevice().updateDescriptorSets(1, &skyWrite, 0, nullptr);
		}

		// create skybox pipeline via factory
		pUtils::EffectCreationInfo skyInfo{};
		skyInfo.stages = {
			{"shaders_out/skydome.vert.spv", vk::ShaderStageFlagBits::eVertex},
			{"shaders_out/skydome.frag.spv", vk::ShaderStageFlagBits::eFragment}};
		skyInfo.config = pUtils::PipelineConfig::DefaultSkybox();

		skyInfo.descriptorSetlayouts = {m_sky.DescriptorSetLayout.get()};
		skyInfo.pushConstantSize = sizeof(m_sky.PushConstant);
		skyInfo.pushConstantStages = vk::ShaderStageFlagBits::eVertex;
		skyInfo.renderPass = renderPass;
		m_sky.Effect = m_vulkanFactory.CreateEffectTemplate(skyInfo);
	}
	//// --- skydome --- ////

	// global write
	{
		vk::DescriptorBufferInfo bufferInfo{};
		bufferInfo.buffer = *m_GlobalUBOBuffer.buffer;
		bufferInfo.offset = 0;
		bufferInfo.range = sizeof(pUBO::GlobalUBO);

		vk::WriteDescriptorSet write{};
		write.dstSet = m_descriptorSets.Global;
		write.dstBinding = 0;
		write.descriptorType = vk::DescriptorType::eUniformBuffer;
		write.descriptorCount = 1;
		write.pBufferInfo = &bufferInfo;

		m_context.GetDevice().updateDescriptorSets(1, &write, 0, nullptr);
	}

	// create phong pipeline via factory
	pUtils::EffectCreationInfo phongInfo{};
	phongInfo.stages = {
		{"shaders_out/phong.vert.spv", vk::ShaderStageFlagBits::eVertex},
		{"shaders_out/phong.frag.spv", vk::ShaderStageFlagBits::eFragment}};
	phongInfo.config = pUtils::PipelineConfig::DefaultOpaque();

	phongInfo.descriptorSetlayouts = {
		m_descriptorSetLayouts.Global.get(),		   // Set 0
		m_descriptorSetLayouts.BindlessTextures.get(), // Set 1
		m_descriptorSetLayouts.Terrain.get()		   // Set 2
	};
	phongInfo.pushConstantSize = sizeof(pPushConstants::PhongMaterialPC);
	phongInfo.pushConstantStages = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;
	phongInfo.renderPass = renderPass;
	phongInfo.vertexBindingDescription = Vertex::GetBindingDescription();
	phongInfo.vertexAttributeDescriptions = Vertex::GetAttributeDescriptions();

	assert(m_descriptorSetLayouts.Global.get() != VK_NULL_HANDLE && "Global layout is null!");
	assert(m_descriptorSetLayouts.Terrain.get() != VK_NULL_HANDLE && "Terrain layout is null!");

	m_pipelines.Terrain = m_vulkanFactory.CreateEffectTemplate(phongInfo);

	// load prop
	{
		pUBO::PhongMaterialUBO uboMaterialData;
		uboMaterialData.hasTexture = 1;

		std::vector<uint32_t> textures(2);
		textures[0] = m_assetManager->LoadTexture(
			"./assets/textures/snowman.png",
			m_linearSampler.get());

		material2 = m_vulkanFactory.CreateMaterial(
			&m_pipelines.Terrain,
			*m_descriptorPool,
			textures,
			&uboMaterialData,
			sizeof(uboMaterialData),
			2);

		//GameObject& snowman =
		//	SpawnGameObject(
		//		m_assetManager->LoadGeometry("./assets/snowman.glb"),
		//		&material2,
		//		1.0f,
		//		true,
		//		Info::snowman_position
		//		);
		//snowman.bodyID = m_physics.AddDynamicBox(Info::snowman_taille, Info::snowman_position);

		GameObject& vehicule =
			SpawnGameObject(
				m_assetManager->LoadGeometry("./assets/primitive.glb"),
				&material2,
				1.0f,
				true,
				Info::vehicule_position
				);
		vehicule.bodyID = m_physics.AddKart(Info::vehicule_position);
		SetActiveCamera(1);
		m_activeCamera->SetTarget(vehicule.transform, glm::vec3(0.0f, 1.5f, 0.0f));
	}

	//////////
	// load map
	{
		pUBO::PhongMaterialUBO uboMaterialData;
		uboMaterialData.hasTexture = 1;
		uboMaterialData.hasNormals = 1;

		std::vector<uint32_t> terrainTextures(2);
		terrainTextures[0] = m_assetManager->LoadTexture(
			"./assets/textures/garage_floor_diff_2k.jpg",
			m_linearSampler.get());
		terrainTextures[1] = m_assetManager->LoadTexture(
			"./assets/textures/garage_floor_nor_gl_2k.jpg",
			m_linearSampler.get());

		material1 = m_vulkanFactory.CreateMaterial(
			&m_pipelines.Terrain,
			*m_descriptorPool,
			terrainTextures,
			&uboMaterialData,
			sizeof(uboMaterialData),
			2);

		GameObject& game_area =
			SpawnGameObject(
				m_assetManager->LoadGeometry("./assets/game_area.glb"),
				&material1,
				5.0f,
				false,
				Info::game_area_position);
		game_area.bodyID = m_physics.Loadmap(Info::game_area_position);

	}

	// create hologram pipeline via factory
	pUtils::EffectCreationInfo holoInfo{};
	holoInfo.stages = {
		{"shaders_out/hologram.vert.spv", vk::ShaderStageFlagBits::eVertex},
		{"shaders_out/hologram.frag.spv", vk::ShaderStageFlagBits::eFragment}};
	holoInfo.config = pUtils::PipelineConfig::DefaultTransparent();

	holoInfo.descriptorSetlayouts = {
		m_descriptorSetLayouts.Global.get(),		   // Set 0
		m_descriptorSetLayouts.BindlessTextures.get(), // Set 1
		m_descriptorSetLayouts.Hologram.get()		   // Set 2
	};
	holoInfo.pushConstantSize = sizeof(pPushConstants::PhongMaterialPC);
	holoInfo.pushConstantStages = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;
	holoInfo.renderPass = renderPass;
	holoInfo.vertexBindingDescription = Vertex::GetBindingDescription();
	holoInfo.vertexAttributeDescriptions = Vertex::GetAttributeDescriptions();

	assert(m_descriptorSetLayouts.Global.get() != VK_NULL_HANDLE && "Global layout is null!");
	assert(m_descriptorSetLayouts.Hologram.get() != VK_NULL_HANDLE && "Hologram layout is null!");

	m_pipelines.Hologram = m_vulkanFactory.CreateEffectTemplate(holoInfo);

	//////////
	// load checkpoint
	{
		pUBO::HologramMaterialUBO uboMaterialData;
		uboMaterialData.diffuseColor = {0.0f, 0.9f, 1.0f, 0.3f};
		uboMaterialData.hasTexture = 0;
		uboMaterialData.hasNormals = 0;

		std::vector<uint32_t> terrainTextures(2);
		//terrainTextures[0] = m_assetManager->LoadTexture(
		//	"./assets/textures/garage_floor_diff_2k.jpg",
		//	m_linearSampler.get());
		//terrainTextures[1] = m_assetManager->LoadTexture(
		//	"./assets/textures/garage_floor_nor_gl_2k.jpg",
		//	m_linearSampler.get());

		material3 = m_vulkanFactory.CreateMaterial(
			&m_pipelines.Hologram,
			*m_descriptorPool,
			terrainTextures,
			&uboMaterialData,
			sizeof(uboMaterialData),
			2);

		GameObject& checkpoint1 =
			SpawnGameObject(
				m_assetManager->LoadGeometry("./assets/checkpoint.glb"),
				&material3,
				5.0f,
				false,
				Info::checkpoint1_position,
				true);
		checkpoint1.bodyID = m_physics.LoadCheckpoint(Info::checkpoint1_position);

		GameObject& checkpoint2 =
			SpawnGameObject(
				m_assetManager->LoadGeometry("./assets/checkpoint.glb"),
				&material3,
				5.0f,
				false,
				Info::checkpoint2_position,
				true);
		checkpoint2.bodyID = m_physics.LoadCheckpoint(Info::checkpoint2_position);

		GameObject& checkpoint3 =
			SpawnGameObject(
				m_assetManager->LoadGeometry("./assets/checkpoint.glb"),
				&material3,
				5.0f,
				false,
				Info::checkpoint3_position,
				true);
		checkpoint3.bodyID = m_physics.LoadCheckpoint(Info::checkpoint3_position);

		GameObject& checkpoint4 =
			SpawnGameObject(
				m_assetManager->LoadGeometry("./assets/checkpoint.glb"),
				&material3,
				5.0f,
				false,
				Info::checkpoint4_position,
				true);
		checkpoint4.bodyID = m_physics.LoadCheckpoint(Info::checkpoint4_position);

		GameObject& checkpoint5 =
			SpawnGameObject(
				m_assetManager->LoadGeometry("./assets/checkpoint.glb"),
				&material3,
				5.0f,
				false,
				Info::checkpoint5_position,
				true);
		checkpoint5.bodyID = m_physics.LoadCheckpoint(Info::checkpoint5_position);
	}

	m_physics.AddGravity(Info::gravity);
	//////////
}

void HeightmapScene::Update(double dt)
{	
	Scene::Update(dt);

	m_finiteStateMachine.Update(dt);

	dt *= GameTime::TimeScale;

	// Inputs appliqués au vehicule
	m_physics.UpdateVehiculeInput(m_isPaused);

	// Update de la physique
	m_physics.Update(dt);

	auto surfaceExtents = m_context.GetSurfaceExtents();
	float aspectRatio = static_cast<float>(surfaceExtents.width) / static_cast<float>(surfaceExtents.height);

	//SwapCameras();
	// TODO:
	//Devrait etre encapsule dans un game state ou qq part d'autre qu'ici cuz UpdateCameraRotation est pas bound au dt pour bouger
	UpdateCameraMovement(dt);
	TogglePauseGame();
	if(m_context.m_cursorLocked && !m_isPaused)
		UpdateCameraRotation();

	// update sky constants
	{
		glm::mat4 invProj = glm::inverse(m_activeCamera->GetProjectionMatrix(aspectRatio));
		glm::mat4 invView = glm::inverse(glm::mat3(m_activeCamera->GetViewMatrix()));
		m_sky.PushConstant.invViewProj = invView * invProj;
	}

	// update global constants
	{
		m_globalUBO.cameraPosition = glm::vec4(m_activeCamera->m_transform.GetWorldPosition(), 1);
		m_globalUBO.lightDirection = -glm::vec4(5, 5, 5, 1); // just write light position relative to origin
		m_globalUBO.projection = m_activeCamera->GetProjectionMatrix(aspectRatio);
		m_globalUBO.view = m_activeCamera->GetViewMatrix();

		{
			auto bufferPtr = m_context.GetDevice().mapMemory(*m_GlobalUBOBuffer.memory, 0, sizeof(m_globalUBO));
			memcpy(bufferPtr, &m_globalUBO, sizeof(m_globalUBO));
			m_context.GetDevice().unmapMemory(*m_GlobalUBOBuffer.memory);
		}
	}

	{
		m_renderQueue.Clear();

		glm::vec3 camPos = m_activeCamera->m_transform.GetWorldPosition();
		glm::mat4 viewProj = m_globalUBO.projection * m_globalUBO.view;
		Fustrum fustrum = Fustrum::FromViewProjection(viewProj);

		for(const auto& obj : m_gameObjects)
		{
			if(!obj || !obj->m_mesh || !obj->m_material || !obj->m_material->effectTemplate)
				continue;

			Culling::AABB worldBox = Culling::TransformAABB(obj->m_mesh->localAABB, obj->transform.GetWorldMatrix());
			if(!fustrum.IsBoxVisible(worldBox))
			{
				continue;
			}

			// Not sure about this check
			if(m_physics.IsBodyActive(obj->bodyID))
			{
				{
					// Update de la position de l'objet :
					obj->transform.SetPosition(m_physics.GetPosition(obj->bodyID));

					// Update de la rotation de l'objet :
					obj->transform.SetRotation(m_physics.GetRotation(obj->bodyID));
				}

				RenderCommand cmd{};
				cmd.mesh = obj->m_mesh;
				cmd.material = obj->m_material;

				cmd.pipelineHandle = *obj->m_material->effectTemplate->pipeline;
				cmd.layoutHandle = *obj->m_material->effectTemplate->layout;

				glm::vec3 objPos = glm::vec3(obj->transform.GetWorldMatrix()[3]);
				cmd.cameraDistanceSq = pow(glm::distance(camPos, objPos), 2);

				//if(obj->m_material shader type phong)
				{
					pPushConstants::PhongMaterialPC pc{};
					pc.worldMatrix = obj->transform.GetWorldMatrix();
					pc.uvScale = obj->uvScale;
					pc.diffuseTextureIndex = obj->m_material->diffuseTextureIndex;
					pc.normalTextureIndex = obj->m_material->normalTextureIndex;

					cmd.pushCallback = [pc](vk::CommandBuffer cb,
											vk::PipelineLayout layout)
					{
						cb.pushConstants(
							layout,
							vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment,
							0, sizeof(pc), &pc);
					};
				};
				m_renderQueue.Submit(cmd, obj->m_material->isTransparent);
			}
		}
	}
}

void HeightmapScene::Draw(const DrawInfo& drawInfo)
{
	//if(!m_pipelines.Terrain.pipeline || !m_pipelines.Skybox.pipeline)
	//{
	//	CreatePipelines(drawInfo.renderPass);
	//}

	// Draw the sky first
	{
		drawInfo.commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *m_sky.Effect.pipeline);
		drawInfo.commandBuffer.bindDescriptorSets(
			vk::PipelineBindPoint::eGraphics,
			*m_sky.Effect.layout,
			0, 1,
			&m_sky.DescriptorSet,
			0, nullptr);

		drawInfo.commandBuffer.pushConstants(
			*m_sky.Effect.layout,
			vk::ShaderStageFlagBits::eVertex,
			0, sizeof(m_sky.PushConstant), &m_sky.PushConstant);

		drawInfo.commandBuffer.draw(6, 1, 0, 0);
	}

	m_renderQueue.SortAndFlush(drawInfo.commandBuffer, m_descriptorSets.Global, m_bindlessDescriptorSet);

	//m_helpText.Render(m_uiRenderer, drawInfo);
}

void HeightmapScene::Restart()
{
	// Pacrourt des game object et setPostition a leur initial Pos
	// +
	// Reset Checkpoints

	m_isPaused = false;

	m_physics.ResetCheckpoints();

	for(const auto& obj : m_gameObjects)
	{
		if(!obj || !obj->m_mesh || !obj->m_material || !obj->m_material->effectTemplate)
			continue;
		if (obj->isCheckpoint)
		{
			obj->bodyID = m_physics.LoadCheckpoint(obj->m_initialPosition);
		}
		else {
			m_physics.setPosition(obj->bodyID, obj->m_initialPosition);
		}	
	}

	cout << "La partie recommence !" << endl;
}

void HeightmapScene::CreateDescriptorSetLayouts()
{
	//Global descriptor set layout
	{
		auto layoutBinding = vk::DescriptorSetLayoutBinding{};
		layoutBinding.setBinding(0);
		layoutBinding.setDescriptorType(vk::DescriptorType::eUniformBuffer);
		layoutBinding.setDescriptorCount(1);
		layoutBinding.setStageFlags(vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment);

		vk::DescriptorSetLayoutCreateInfo createInfo{};
		createInfo.setBindingCount(1);
		createInfo.setPBindings(&layoutBinding);

		m_descriptorSetLayouts.Global = m_context.GetDevice().createDescriptorSetLayoutUnique(createInfo);
	}

	// Bindless descriptor set layout
	{
		vk::DescriptorBindingFlagsEXT bindingFlags =
			vk::DescriptorBindingFlagBitsEXT::eUpdateAfterBind |
			vk::DescriptorBindingFlagBitsEXT::ePartiallyBound;

		vk::DescriptorSetLayoutBindingFlagsCreateInfoEXT layoutFlagsInfo{};
		layoutFlagsInfo.bindingCount = 1;
		layoutFlagsInfo.pBindingFlags = &bindingFlags;

		auto layoutBinding = vk::DescriptorSetLayoutBinding{};
		layoutBinding.binding = 0;
		layoutBinding.descriptorType = vk::DescriptorType::eCombinedImageSampler;
		layoutBinding.descriptorCount = MAX_BINDLESS_TEXTURES;
		layoutBinding.stageFlags = vk::ShaderStageFlagBits::eFragment;

		vk::DescriptorSetLayoutCreateInfo createInfo{};
		createInfo.pNext = &layoutFlagsInfo;
		createInfo.flags = vk::DescriptorSetLayoutCreateFlagBits::eUpdateAfterBindPool;
		createInfo.bindingCount = 1;
		createInfo.pBindings = &layoutBinding;

		m_descriptorSetLayouts.BindlessTextures = m_context.GetDevice().createDescriptorSetLayoutUnique(createInfo);
	}

	// terrain descriptor set layout
	{
		auto layoutBinding = vk::DescriptorSetLayoutBinding{};
		layoutBinding.setBinding(0);
		layoutBinding.setDescriptorType(vk::DescriptorType::eUniformBuffer);
		layoutBinding.setDescriptorCount(1);
		layoutBinding.setStageFlags(vk::ShaderStageFlagBits::eFragment);

		vk::DescriptorSetLayoutCreateInfo createInfo{};
		createInfo.setBindingCount(1);
		createInfo.setPBindings(&layoutBinding);

		m_descriptorSetLayouts.Terrain = m_context.GetDevice().createDescriptorSetLayoutUnique(createInfo);
	}

	// hologram descriptor set layout
	{
		auto layoutBinding = vk::DescriptorSetLayoutBinding{};
		layoutBinding.setBinding(0);
		layoutBinding.setDescriptorType(vk::DescriptorType::eUniformBuffer);
		layoutBinding.setDescriptorCount(1);
		layoutBinding.setStageFlags(vk::ShaderStageFlagBits::eFragment);

		vk::DescriptorSetLayoutCreateInfo createInfo{};
		createInfo.setBindingCount(1);
		createInfo.setPBindings(&layoutBinding);

		m_descriptorSetLayouts.Hologram = m_context.GetDevice().createDescriptorSetLayoutUnique(createInfo);
	}

	//sky descriptor set layout
	{
		auto layoutBinding = vk::DescriptorSetLayoutBinding{};
		layoutBinding.setBinding(0);
		layoutBinding.setDescriptorType(vk::DescriptorType::eCombinedImageSampler);
		layoutBinding.setDescriptorCount(1);
		layoutBinding.setStageFlags(vk::ShaderStageFlagBits::eFragment);

		vk::DescriptorSetLayoutCreateInfo createInfo{};
		createInfo.setBindingCount(1);
		createInfo.setPBindings(&layoutBinding);

		m_sky.DescriptorSetLayout = m_context.GetDevice().createDescriptorSetLayoutUnique(createInfo);
	}
}

void HeightmapScene::CreateDescriptorPool()
{
	// regular pool
	{
		std::array<vk::DescriptorPoolSize, 2> poolSizes{};

		{
			poolSizes[0].type = vk::DescriptorType::eUniformBuffer;
			poolSizes[0].descriptorCount = 128;

			poolSizes[1].type = vk::DescriptorType::eCombinedImageSampler;
			poolSizes[1].descriptorCount = 128;
		}

		vk::DescriptorPoolCreateInfo poolCreateInfo{};
		poolCreateInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
		poolCreateInfo.pPoolSizes = poolSizes.data();
		poolCreateInfo.maxSets = 16;

		m_descriptorPool = m_context.GetDevice().createDescriptorPoolUnique(poolCreateInfo);
	}

	// bindless texture pool
	{
		vk::DescriptorPoolSize poolSize{};

		poolSize.type = vk::DescriptorType::eCombinedImageSampler;
		poolSize.descriptorCount = MAX_BINDLESS_TEXTURES;

		vk::DescriptorPoolCreateInfo poolCreateInfo{};
		poolCreateInfo.flags = vk::DescriptorPoolCreateFlagBits::eUpdateAfterBind;
		poolCreateInfo.maxSets = 1;
		poolCreateInfo.poolSizeCount = 1;
		poolCreateInfo.pPoolSizes = &poolSize;

		m_bindlessDescriptorPool = m_context.GetDevice().createDescriptorPoolUnique(poolCreateInfo);
	}
}

void HeightmapScene::AllocateDescriptorSets()
{
	// global allocation
	{
		vk::DescriptorSetAllocateInfo allocInfo{};
		allocInfo.descriptorPool = m_descriptorPool.get();
		allocInfo.descriptorSetCount = 1;
		allocInfo.pSetLayouts = &m_descriptorSetLayouts.Global.get();
		m_descriptorSets.Global = m_context.GetDevice().allocateDescriptorSets(allocInfo)[0];
	}
	// bindless allocation
	{
		vk::DescriptorSetAllocateInfo allocInfo{};
		allocInfo.descriptorPool = m_bindlessDescriptorPool.get();
		allocInfo.descriptorSetCount = 1;
		allocInfo.pSetLayouts = &m_descriptorSetLayouts.BindlessTextures.get();
		m_bindlessDescriptorSet = m_context.GetDevice().allocateDescriptorSets(allocInfo)[0];
	}
	// sky allocation
	{
		vk::DescriptorSetAllocateInfo allocInfo{};
		allocInfo.descriptorPool = m_descriptorPool.get();
		allocInfo.descriptorSetCount = 1;
		allocInfo.pSetLayouts = &m_sky.DescriptorSetLayout.get();
		m_sky.DescriptorSet = m_context.GetDevice().allocateDescriptorSets(allocInfo)[0];
	}
}

void HeightmapScene::Shutdown()
{
	m_sky = {};

	m_gameObjects.clear();
	m_renderQueue.Clear();

	m_assetManager.reset();
}

inline GameObject& HeightmapScene::SpawnGameObject(ROTs::GeometryData* mesh, ROTs::Material* material, float uvScale, bool isDynamic, glm::vec3 initialPosition, bool isCheckpoint)
{
	auto objPtr = std::make_unique<GameObject>();
	GameObject& obj = *objPtr;

	obj.m_mesh = mesh;
	obj.m_material = material;
	obj.uvScale = uvScale;
	obj.isDynamic = isDynamic;
	obj.m_initialPosition = initialPosition;
	obj.isCheckpoint = isCheckpoint;

	m_gameObjects.push_back(std::move(objPtr));
	return obj;
}
