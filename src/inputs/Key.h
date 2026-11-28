#pragma once
#include <GLFW/glfw3.h>
#include <iostream>

class InputHandler;

class Key
{
friend class InputHandler;

private:
	int m_code;
	int m_state = GLFW_RELEASE;
	bool m_wasPressedThisFrame = false;
	bool m_wasReleasedThisFrame = false;


public:
	Key(int code);
	bool WasPressedThisFrame() const
	{
		return m_wasPressedThisFrame;
	}

	bool IsPressed() const
	{
		return m_state == GLFW_PRESS || m_state == GLFW_REPEAT;
	}

	bool WasReleasedThisFrame() const
	{
		return m_wasReleasedThisFrame;
	}

	bool IsNotPressed() const
	{
		return m_state == GLFW_RELEASE; 
	}

private:
	void UpdateState(int state)
	{
		if(state == GLFW_PRESS) 
		{
			m_wasPressedThisFrame = true;
		}

		if(state == GLFW_RELEASE)
		{
			m_wasReleasedThisFrame = true;
		}

		m_state = state;
	}
	
	void ResetWasPressedThisFrame()
	{
		m_wasPressedThisFrame = false;
	}

	void ResetWasReleasedThisFrame()
	{
		m_wasReleasedThisFrame = false;
	}

};
