#pragma once

#include "Scene.h"
#include <memory>
#include <vector>

class State
{
protected:
	Scene* m_scene = nullptr;

	void ShowUIElements()
	{
		std::vector<const UIElement*> elements;
		elements.reserve(m_uiElems.size());
		for(const auto& element : m_uiElems)
		{
			elements.push_back(element.get());
		}
		m_scene->SetUIElements(std::move(elements));
	}

	void ClearUIElements() 
	{
		m_scene->SetUIElements({});
	}

public:
	std::vector<std::unique_ptr<UIElement>> m_uiElems;

	State() = default;
	explicit State(Scene* scene) : m_scene(scene) {}
	virtual void Enter() = 0;
	virtual void Update(float dt) = 0;
	virtual void Exit() = 0;
	virtual ~State() = default;
};
