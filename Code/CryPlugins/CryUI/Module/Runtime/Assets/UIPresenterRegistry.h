#pragma once

#include "Runtime/Assets/IUIPagePresenter.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace CryUI
{

class CUIPresenterRegistry
{
public:
	using FPresenterFactory = std::function<std::unique_ptr<IUIPagePresenter>()>;

	void RegisterFactory(const std::string& pageId, FPresenterFactory factory)
	{
		m_factories[pageId] = std::move(factory);
	}

	std::unique_ptr<IUIPagePresenter> CreatePresenter(const std::string& pageId) const
	{
		auto it = m_factories.find(pageId);
		if (it == m_factories.end() || !it->second)
		{
			return nullptr;
		}

		return it->second();
	}

	bool HasPresenter(const std::string& pageId) const
	{
		return m_factories.find(pageId) != m_factories.end();
	}

private:
	std::unordered_map<std::string, FPresenterFactory> m_factories;
};

}