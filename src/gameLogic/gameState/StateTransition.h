#pragma once

#include <functional>
#include <utility>

class State;

class StateTransition
{
private:
	State& m_from;
	State& m_to;
	std::function<bool()> m_condition;

public:
	StateTransition(State& from, State& to, std::function<bool()> condition) :
		m_from(from), m_to(to), m_condition(std::move(condition))
	{
	}

	State& GetFromState() const { return m_from; }
	State& GetToState() const { return m_to; }

	bool CanTransition() const
	{
		return m_condition && m_condition();
	}
};
