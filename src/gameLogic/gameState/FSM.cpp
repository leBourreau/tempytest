#include "FSM.h"

void FSM::AddTransition(State& from, State& to, function<bool()> condition)
{
	StateTransition transition{from, to, condition};
	stateTransitions[&from].emplace_back(transition);
}

void FSM::AddInitialTransition(State* state)
{
	m_currentState = state;
	m_entered = false;
}

void FSM::ChangeCurrentState(StateTransition& transition)
{
	m_currentState->Exit();
	m_currentState = &transition.GetToState();
	m_currentState->Enter();
}

void FSM::Update(float dt)
{
	if(!m_currentState) return;
	if(!m_entered)
	{
		m_currentState->Enter();
		m_entered = true;
	}
	bool flag;

	do
	{
		flag = false;
		for(auto& transition : stateTransitions[m_currentState])
		{
			if(transition.CanTransition())
			{
				ChangeCurrentState(transition);
				flag = true;
				break;
			}
		}
	} while(flag);

	m_currentState->Update(dt);
}
