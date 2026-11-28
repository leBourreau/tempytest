#pragma once

#include <unordered_map>
#include <utility>
#include <vector>
#include <GLFW/glfw3.h>
#include "Key.h"

class InputHandler
{
public:
    using KeyCode = int;
    using GLFWKeystate = int;

	static InputHandler& get()
	{
		static InputHandler instance;
		return instance;
	}

    const Key& GetKey(KeyCode keycode) const;
	void UpdateKey(KeyCode keycode, GLFWKeystate state);
	void UpdateKeys();
	void UpdateMousePos(double mouseX, double mouseY);
	
	double GetLastMouseX() const
	{
		return m_lastMouseX;
	}
	double GetLastMouseY() const
	{
		return m_lastMouseY;
	}
	double GetCurrentMouseX() const
	{
		return m_currentMouseX;
	}
	double GetCurrentMouseY() const
	{
		return m_currentMouseY;
	}

private:
    std::unordered_map<KeyCode, Key> m_keys;
	std::vector<std::pair<KeyCode, GLFWKeystate>> m_keyActions;
	std::vector<KeyCode> m_releasedKeys;
	std::vector<KeyCode> m_pressedThisFrameKeys;
	
	double m_lastMouseX = 0;
	double m_currentMouseX = 0;
	double m_lastMouseY = 0;
	double m_currentMouseY = 0;

	bool m_firstMouse = true;
	
	
	InputHandler();
	InputHandler(const InputHandler&) = delete;
	InputHandler& operator=(const InputHandler&) = delete;
};
