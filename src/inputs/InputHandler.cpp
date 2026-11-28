#include "InputHandler.h"
#include <algorithm>

InputHandler::InputHandler()
    : m_keys{
        {GLFW_KEY_SPACE, Key(GLFW_KEY_SPACE)},
        {GLFW_KEY_APOSTROPHE, Key(GLFW_KEY_APOSTROPHE)},
        {GLFW_KEY_COMMA, Key(GLFW_KEY_COMMA)},
        {GLFW_KEY_MINUS, Key(GLFW_KEY_MINUS)},
        {GLFW_KEY_PERIOD, Key(GLFW_KEY_PERIOD)},
        {GLFW_KEY_SLASH, Key(GLFW_KEY_SLASH)},
        {GLFW_KEY_0, Key(GLFW_KEY_0)},
        {GLFW_KEY_1, Key(GLFW_KEY_1)},
        {GLFW_KEY_2, Key(GLFW_KEY_2)},
        {GLFW_KEY_3, Key(GLFW_KEY_3)},
        {GLFW_KEY_4, Key(GLFW_KEY_4)},
        {GLFW_KEY_5, Key(GLFW_KEY_5)},
        {GLFW_KEY_6, Key(GLFW_KEY_6)},
        {GLFW_KEY_7, Key(GLFW_KEY_7)},
        {GLFW_KEY_8, Key(GLFW_KEY_8)},
        {GLFW_KEY_9, Key(GLFW_KEY_9)},
        {GLFW_KEY_SEMICOLON, Key(GLFW_KEY_SEMICOLON)},
        {GLFW_KEY_EQUAL, Key(GLFW_KEY_EQUAL)},
        {GLFW_KEY_A, Key(GLFW_KEY_A)},
        {GLFW_KEY_B, Key(GLFW_KEY_B)},
        {GLFW_KEY_C, Key(GLFW_KEY_C)},
        {GLFW_KEY_D, Key(GLFW_KEY_D)},
        {GLFW_KEY_E, Key(GLFW_KEY_E)},
        {GLFW_KEY_F, Key(GLFW_KEY_F)},
        {GLFW_KEY_G, Key(GLFW_KEY_G)},
        {GLFW_KEY_H, Key(GLFW_KEY_H)},
        {GLFW_KEY_I, Key(GLFW_KEY_I)},
        {GLFW_KEY_J, Key(GLFW_KEY_J)},
        {GLFW_KEY_K, Key(GLFW_KEY_K)},
        {GLFW_KEY_L, Key(GLFW_KEY_L)},
        {GLFW_KEY_M, Key(GLFW_KEY_M)},
        {GLFW_KEY_N, Key(GLFW_KEY_N)},
        {GLFW_KEY_O, Key(GLFW_KEY_O)},
        {GLFW_KEY_P, Key(GLFW_KEY_P)},
        {GLFW_KEY_Q, Key(GLFW_KEY_Q)},
        {GLFW_KEY_R, Key(GLFW_KEY_R)},
        {GLFW_KEY_S, Key(GLFW_KEY_S)},
        {GLFW_KEY_T, Key(GLFW_KEY_T)},
        {GLFW_KEY_U, Key(GLFW_KEY_U)},
        {GLFW_KEY_V, Key(GLFW_KEY_V)},
        {GLFW_KEY_W, Key(GLFW_KEY_W)},
        {GLFW_KEY_X, Key(GLFW_KEY_X)},
        {GLFW_KEY_Y, Key(GLFW_KEY_Y)},
        {GLFW_KEY_Z, Key(GLFW_KEY_Z)},
        {GLFW_KEY_LEFT_BRACKET, Key(GLFW_KEY_LEFT_BRACKET)},
        {GLFW_KEY_BACKSLASH, Key(GLFW_KEY_BACKSLASH)},
        {GLFW_KEY_RIGHT_BRACKET, Key(GLFW_KEY_RIGHT_BRACKET)},
        {GLFW_KEY_GRAVE_ACCENT, Key(GLFW_KEY_GRAVE_ACCENT)},
        {GLFW_KEY_WORLD_1, Key(GLFW_KEY_WORLD_1)},
        {GLFW_KEY_WORLD_2, Key(GLFW_KEY_WORLD_2)},
        {GLFW_KEY_ESCAPE, Key(GLFW_KEY_ESCAPE)},
        {GLFW_KEY_ENTER, Key(GLFW_KEY_ENTER)},
        {GLFW_KEY_TAB, Key(GLFW_KEY_TAB)},
        {GLFW_KEY_BACKSPACE, Key(GLFW_KEY_BACKSPACE)},
        {GLFW_KEY_INSERT, Key(GLFW_KEY_INSERT)},
        {GLFW_KEY_DELETE, Key(GLFW_KEY_DELETE)},
        {GLFW_KEY_RIGHT, Key(GLFW_KEY_RIGHT)},
        {GLFW_KEY_LEFT, Key(GLFW_KEY_LEFT)},
        {GLFW_KEY_DOWN, Key(GLFW_KEY_DOWN)},
        {GLFW_KEY_UP, Key(GLFW_KEY_UP)},
        {GLFW_KEY_PAGE_UP, Key(GLFW_KEY_PAGE_UP)},
        {GLFW_KEY_PAGE_DOWN, Key(GLFW_KEY_PAGE_DOWN)},
        {GLFW_KEY_HOME, Key(GLFW_KEY_HOME)},
        {GLFW_KEY_END, Key(GLFW_KEY_END)},
        {GLFW_KEY_CAPS_LOCK, Key(GLFW_KEY_CAPS_LOCK)},
        {GLFW_KEY_SCROLL_LOCK, Key(GLFW_KEY_SCROLL_LOCK)},
        {GLFW_KEY_NUM_LOCK, Key(GLFW_KEY_NUM_LOCK)},
        {GLFW_KEY_PRINT_SCREEN, Key(GLFW_KEY_PRINT_SCREEN)},
        {GLFW_KEY_PAUSE, Key(GLFW_KEY_PAUSE)},
        {GLFW_KEY_F1, Key(GLFW_KEY_F1)},
        {GLFW_KEY_F2, Key(GLFW_KEY_F2)},
        {GLFW_KEY_F3, Key(GLFW_KEY_F3)},
        {GLFW_KEY_F4, Key(GLFW_KEY_F4)},
        {GLFW_KEY_F5, Key(GLFW_KEY_F5)},
        {GLFW_KEY_F6, Key(GLFW_KEY_F6)},
        {GLFW_KEY_F7, Key(GLFW_KEY_F7)},
        {GLFW_KEY_F8, Key(GLFW_KEY_F8)},
        {GLFW_KEY_F9, Key(GLFW_KEY_F9)},
        {GLFW_KEY_F10, Key(GLFW_KEY_F10)},
        {GLFW_KEY_F11, Key(GLFW_KEY_F11)},
        {GLFW_KEY_F12, Key(GLFW_KEY_F12)},
        {GLFW_KEY_F13, Key(GLFW_KEY_F13)},
        {GLFW_KEY_F14, Key(GLFW_KEY_F14)},
        {GLFW_KEY_F15, Key(GLFW_KEY_F15)},
        {GLFW_KEY_F16, Key(GLFW_KEY_F16)},
        {GLFW_KEY_F17, Key(GLFW_KEY_F17)},
        {GLFW_KEY_F18, Key(GLFW_KEY_F18)},
        {GLFW_KEY_F19, Key(GLFW_KEY_F19)},
        {GLFW_KEY_F20, Key(GLFW_KEY_F20)},
        {GLFW_KEY_F21, Key(GLFW_KEY_F21)},
        {GLFW_KEY_F22, Key(GLFW_KEY_F22)},
        {GLFW_KEY_F23, Key(GLFW_KEY_F23)},
        {GLFW_KEY_F24, Key(GLFW_KEY_F24)},
        {GLFW_KEY_F25, Key(GLFW_KEY_F25)},
        {GLFW_KEY_KP_0, Key(GLFW_KEY_KP_0)},
        {GLFW_KEY_KP_1, Key(GLFW_KEY_KP_1)},
        {GLFW_KEY_KP_2, Key(GLFW_KEY_KP_2)},
        {GLFW_KEY_KP_3, Key(GLFW_KEY_KP_3)},
        {GLFW_KEY_KP_4, Key(GLFW_KEY_KP_4)},
        {GLFW_KEY_KP_5, Key(GLFW_KEY_KP_5)},
        {GLFW_KEY_KP_6, Key(GLFW_KEY_KP_6)},
        {GLFW_KEY_KP_7, Key(GLFW_KEY_KP_7)},
        {GLFW_KEY_KP_8, Key(GLFW_KEY_KP_8)},
        {GLFW_KEY_KP_9, Key(GLFW_KEY_KP_9)},
        {GLFW_KEY_KP_DECIMAL, Key(GLFW_KEY_KP_DECIMAL)},
        {GLFW_KEY_KP_DIVIDE, Key(GLFW_KEY_KP_DIVIDE)},
        {GLFW_KEY_KP_MULTIPLY, Key(GLFW_KEY_KP_MULTIPLY)},
        {GLFW_KEY_KP_SUBTRACT, Key(GLFW_KEY_KP_SUBTRACT)},
        {GLFW_KEY_KP_ADD, Key(GLFW_KEY_KP_ADD)},
        {GLFW_KEY_KP_ENTER, Key(GLFW_KEY_KP_ENTER)},
        {GLFW_KEY_KP_EQUAL, Key(GLFW_KEY_KP_EQUAL)},
        {GLFW_KEY_LEFT_SHIFT, Key(GLFW_KEY_LEFT_SHIFT)},
        {GLFW_KEY_LEFT_CONTROL, Key(GLFW_KEY_LEFT_CONTROL)},
        {GLFW_KEY_LEFT_ALT, Key(GLFW_KEY_LEFT_ALT)},
        {GLFW_KEY_LEFT_SUPER, Key(GLFW_KEY_LEFT_SUPER)},
        {GLFW_KEY_RIGHT_SHIFT, Key(GLFW_KEY_RIGHT_SHIFT)},
        {GLFW_KEY_RIGHT_CONTROL, Key(GLFW_KEY_RIGHT_CONTROL)},
        {GLFW_KEY_RIGHT_ALT, Key(GLFW_KEY_RIGHT_ALT)},
        {GLFW_KEY_RIGHT_SUPER, Key(GLFW_KEY_RIGHT_SUPER)},
        {GLFW_KEY_MENU, Key(GLFW_KEY_MENU)},
    }
{
}

const Key& InputHandler::GetKey(KeyCode keycode) const
{
	return m_keys.at(keycode);
}

void InputHandler::UpdateKey(KeyCode keycode, GLFWKeystate state)
{
	m_keyActions.push_back(std::pair(keycode, state));
}

void InputHandler::UpdateKeys()
{
	std::for_each(m_releasedKeys.begin(), m_releasedKeys.end(), [&](KeyCode code) {
		m_keys.at(code).ResetWasReleasedThisFrame();
	});

    m_releasedKeys.clear();

    std::for_each(m_pressedThisFrameKeys.begin(), m_pressedThisFrameKeys.end(), [&](KeyCode code) {
		m_keys.at(code).ResetWasPressedThisFrame();
	});

    m_pressedThisFrameKeys.clear();
    
    std::for_each(m_keyActions.begin(), m_keyActions.end(), [&](std::pair<KeyCode, GLFWKeystate>& keyVal) {
		
        auto& key = m_keys.at(keyVal.first);
        key.UpdateState(keyVal.second);

        if(key.WasPressedThisFrame()) 
        {
			m_pressedThisFrameKeys.push_back(keyVal.first);
        }
		
        if(key.WasReleasedThisFrame())
        {
			m_releasedKeys.push_back(keyVal.first);
        }
    });

	m_keyActions.clear();
}

void InputHandler::UpdateMousePos(double posX, double posY)
{
	if(!m_firstMouse)
    {
		m_lastMouseX = m_currentMouseX;
		m_lastMouseY = m_currentMouseY;
		m_currentMouseX = posX;
		m_currentMouseY = posY;
    }
    else
    {
        m_firstMouse = false;
		m_lastMouseX = m_currentMouseX = posX;
		m_lastMouseY = m_currentMouseY = posY;
	}

}


