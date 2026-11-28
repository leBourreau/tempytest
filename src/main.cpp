#include "graphics/Context.h"
#include "graphics/Renderer.h"
#include "graphics/VulkanDef.h"
#include "graphics/VulkanResourceFactory.h"
#include "inputs/InputHandler.h"
#include "scenes/HeightmapScene.h"
#include <GLFW/glfw3.h>
#include <cassert>
#include <cstdio>
#include <graphics/ui/UIRenderer.h>
#include <memory>

static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	InputHandler& inputHandler = InputHandler::get();
	inputHandler.UpdateKey(key, action);
}

int main(int argc, char** argv)
{
	Context context;

	if(!glfwInit())
	{
		printf("Failed to initialize glfw.\r\n");
		return -1;
	}

	if(!glfwVulkanSupported())
	{
		printf("Vulkan not supported.\r\n");
		return -1;
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow* window = glfwCreateWindow(1024, 768, "INF707", NULL, NULL);
	if(!window)
	{
		printf("Failed to create window.\r\n");
		return -1;
	}

	context.CreateInstance();
	context.CreateDevice();

	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkResult result = glfwCreateWindowSurface(context.GetInstance(), window, NULL, &surface);
	assert(result == VK_SUCCESS);

	context.SetSurface(surface);
	context.CreateSwapChain();

	/// RENDERER ///
	Renderer renderer(context);

	/// FACTORY ///
	VulkanResourceFactory resourceFactory(context);

	/// UI RENDERER ///
	auto ui = std::make_shared<UIRenderer>(context, resourceFactory);
	ui->InitializeUIPipelines(renderer.GetRenderPass());
	renderer.SetUIRenderer(ui);

	/// SCENE	///
	auto scene = std::make_shared<HeightmapScene>(context, resourceFactory);
	scene->InitializeGPUResources(renderer.GetRenderPass());
	renderer.SetScene(scene);

	glfwSetKeyCallback(window, KeyCallback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	context.m_cursorLocked = true;

	int width, height;
	glfwGetWindowSize(window, &width, &height);

	glfwSetCursorPos(window, width / 2.0, height / 2.0);

	double lastTime = glfwGetTime();
	while(!glfwWindowShouldClose(window))
	{
		double currentTime = glfwGetTime();
		InputHandler& inputHandler = InputHandler::get();
		double xpos, ypos;
		glfwGetCursorPos(window, &xpos, &ypos);
		inputHandler.UpdateMousePos(xpos, ypos);
		inputHandler.UpdateKeys();

		scene->Update(currentTime - lastTime);
		renderer.Draw();
		glfwPollEvents();

		if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			if(context.m_cursorLocked)
			{
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
				context.m_cursorLocked = false;
			}
		}

		if(!context.m_cursorLocked && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
		{
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
			context.m_cursorLocked = true;
		}

		lastTime = currentTime;
	}

	context.GetQueue().waitIdle();

	glfwDestroyWindow(window);
	glfwTerminate();

	return 0;
}
