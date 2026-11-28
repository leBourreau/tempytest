#pragma once

#include "./graphics/ui/UIElement.h"
#include "State.h"
#include <vector>
#include "inputs/InputHandler.h"

class FinishedState : public State
{
	//public pour l'instant
public:
	using State::State;

private:
	virtual void Enter()
	{
		ShowUIElements();
		GameTime::TimeScale = 0;
	}

	virtual void Update(float dt)
	{
		auto& inputHandler = InputHandler::get();

		if(inputHandler.GetKey(GLFW_KEY_Q).IsPressed())
		{
			exit(-1);
		}
	}

	virtual void Exit()
	{
		m_scene->SetUIElements({});
		GameTime::TimeScale = 1;
	}
};