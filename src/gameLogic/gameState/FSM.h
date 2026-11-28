#pragma once

#include "State.h"
#include "StateTransition.h"
#include <functional>
#include <unordered_map>
#include <vector>

using namespace std;

class FSM
{
private:
	State* m_currentState = nullptr;
	bool m_entered = false;
	unordered_map<State*, vector<StateTransition>> stateTransitions;

public:
	FSM() = default;

	void AddTransition(State& from, State& to, function<bool()> condition);
	void AddInitialTransition(State* state);
	void Update(float dt);
	~FSM() = default;

private:
	void ChangeCurrentState(StateTransition& transition);

};