#pragma once

#include "State.h"
#include <vector>
#include "./graphics/ui/UIElement.h"

class InGameState : public State
{
	//public pour l'instant
public:
	using State::State;

private:
	virtual void Enter()
	{
		ShowUIElements();
	}

	virtual void Update(float dt)
	{

	}

	virtual void Exit()
	{
	}


};