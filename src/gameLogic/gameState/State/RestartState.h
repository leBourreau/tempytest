#pragma once

#include "State.h"
#include <vector>
class RestartState : public State
{
public:
	using State::State;

private:
	virtual void Enter()
	{
		m_scene->Restart();
	}

	virtual void Update(float dt)
	{
	}

	virtual void Exit()
	{
	}
};