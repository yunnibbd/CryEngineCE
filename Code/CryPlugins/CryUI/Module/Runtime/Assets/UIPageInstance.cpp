#include "StdAfx.h"
#include "UIPageInstance.h"

#include <algorithm>

namespace CryUI
{

bool CUIPageInstance::Build(
	const std::string& pageId,
	const std::string& presenterKey,
	const CUIPageAssetRepository& assetRepository,
	const CUIPresenterRegistry& presenterRegistry,
	CUIPageBuilder& builder)
{
	Reset();

	if (!assetRepository.LoadPageAsset(pageId, m_asset))
	{
		return false;
	}

	m_builtPage = builder.Build(m_asset);
	if (!m_builtPage.rootWidget)
	{
		Reset();
		return false;
	}

	m_presenter = presenterRegistry.CreatePresenter(presenterKey);
	if (m_presenter)
	{
		m_presenter->Bind(m_builtPage);
	}

	return true;
}

bool CUIPageInstance::Build(
	const std::string& pageId,
	const CUIPageAssetRepository& assetRepository,
	const CUIPresenterRegistry& presenterRegistry,
	CUIPageBuilder& builder)
{
	return Build(pageId, pageId, assetRepository, presenterRegistry, builder);
}

void CUIPageInstance::Reset()
{
	m_asset = FUIPageAsset{};
	m_builtPage = FUIBuiltPage{};
	m_presenter.reset();
	m_focusIndex = -1;
}

void CUIPageInstance::Tick(float deltaTime)
{
	if (m_presenter)
	{
		m_presenter->Tick(deltaTime);
	}
}

void CUIPageInstance::OnShown()
{
	if (m_presenter)
	{
		m_presenter->OnPageShown();
	}
}

void CUIPageInstance::OnHidden()
{
	if (m_presenter)
	{
		m_presenter->OnPageHidden();
	}
}

bool CUIPageInstance::SetRootVisible(bool visible)
{
	if (!m_builtPage.rootWidget)
	{
		return false;
	}

	m_builtPage.rootWidget->SetVisible(visible);
	return true;
}

bool CUIPageInstance::IsRootVisible() const
{
	if (!m_builtPage.rootWidget)
	{
		return false;
	}

	return m_builtPage.rootWidget->IsVisible();
}

bool CUIPageInstance::BindPresenterAction(const std::string& key, const std::function<void()>& fn)
{
	if (!m_presenter)
	{
		return false;
	}

	return m_presenter->BindActionHandler(key, fn);
}

bool CUIPageInstance::SetPresenterString(const std::string& key, const std::string& value)
{
	if (!m_presenter)
	{
		return false;
	}

	return m_presenter->SetStringValue(key, value);
}

bool CUIPageInstance::SetPresenterFloat(const std::string& key, float value)
{
	if (!m_presenter)
	{
		return false;
	}

	return m_presenter->SetFloatValue(key, value);
}

TSharedPtr<SWidget> CUIPageInstance::FindWidgetById(const std::string& id) const
{
	auto it = m_builtPage.widgetsById.find(id);
	if (it == m_builtPage.widgetsById.end() || !it->second)
	{
		return nullptr;
	}

	return it->second;
}

TSharedPtr<SButton> CUIPageInstance::FindButtonByAction(const std::string& action) const
{
	auto it = m_builtPage.buttonsByAction.find(action);
	if (it == m_builtPage.buttonsByAction.end() || !it->second)
	{
		return nullptr;
	}

	return it->second;
}

TSharedPtr<STextBlock> CUIPageInstance::FindTextBlockById(const std::string& id) const
{
	return FindWidgetByIdAs<STextBlock>(id);
}

TSharedPtr<SProgressBar> CUIPageInstance::FindProgressBarById(const std::string& id) const
{
	return FindWidgetByIdAs<SProgressBar>(id);
}

TSharedPtr<SButton> CUIPageInstance::FindButtonById(const std::string& id) const
{
	return FindWidgetByIdAs<SButton>(id);
}

bool CUIPageInstance::SetVisibleById(const std::string& id, bool visible)
{
	auto widget = FindWidgetById(id);
	if (!widget)
	{
		return false;
	}

	widget->SetVisible(visible);
	return true;
}

bool CUIPageInstance::SetTextById(const std::string& id, const std::string& text)
{
	auto textWidget = FindTextBlockById(id);
	if (!textWidget)
	{
		return false;
	}

	textWidget->SetText(text);
	return true;
}

bool CUIPageInstance::SetProgressById(const std::string& id, float value)
{
	auto progressBar = FindProgressBarById(id);
	if (!progressBar)
	{
		return false;
	}

	value = std::max(0.0f, std::min(value, 1.0f));
	progressBar->SetPercent(value);
	return true;
}

bool CUIPageInstance::BindAction(const std::string& action, const std::function<void()>& fn)
{
	auto button = FindButtonByAction(action);
	if (!button)
	{
		return false;
	}

	button->SetOnClicked(fn);
	return true;
}

bool CUIPageInstance::ClickAction(const std::string& action)
{
	auto button = FindButtonByAction(action);
	if (!button)
	{
		return false;
	}

	button->Click();
	return true;
}

TSharedPtr<SButton> CUIPageInstance::GetFocusedButton() const
{
	if (m_focusIndex < 0 || m_focusIndex >= static_cast<int>(m_builtPage.orderedButtons.size()))
	{
		return nullptr;
	}

	return m_builtPage.orderedButtons[m_focusIndex].second;
}

void CUIPageInstance::ClearNavigation()
{
	for (auto& pair : m_builtPage.orderedButtons)
	{
		if (pair.second)
		{
			pair.second->SetFocused(false);
		}
	}

	m_focusIndex = -1;
}

void CUIPageInstance::FocusButton(int index)
{
	if (m_builtPage.orderedButtons.empty())
	{
		m_focusIndex = -1;
		return;
	}

	index = std::max(0, std::min(index, static_cast<int>(m_builtPage.orderedButtons.size()) - 1));

	for (int i = 0; i < static_cast<int>(m_builtPage.orderedButtons.size()); ++i)
	{
		auto button = m_builtPage.orderedButtons[i].second;
		if (button)
		{
			button->SetFocused(i == index);
		}
	}

	m_focusIndex = index;
}

int CUIPageInstance::FindButtonIndex(const TSharedPtr<SButton>& button) const
{
	if (!button)
	{
		return -1;
	}

	for (int i = 0; i < static_cast<int>(m_builtPage.orderedButtons.size()); ++i)
	{
		if (m_builtPage.orderedButtons[i].second == button)
		{
			return i;
		}
	}

	return -1;
}

void CUIPageInstance::FocusDefaultButton()
{
	if (m_builtPage.defaultButton)
	{
		const int index = FindButtonIndex(m_builtPage.defaultButton);
		if (index >= 0)
		{
			FocusButton(index);
			return;
		}
	}

	if (!m_builtPage.orderedButtons.empty())
	{
		FocusButton(0);
	}
}

void CUIPageInstance::MoveFocus(int delta)
{
	if (m_builtPage.orderedButtons.empty())
	{
		return;
	}

	int nextIndex = m_focusIndex;
	if (nextIndex < 0)
	{
		FocusDefaultButton();
		return;
	}

	nextIndex += delta;

	if (nextIndex < 0)
	{
		nextIndex = static_cast<int>(m_builtPage.orderedButtons.size()) - 1;
	}
	else if (nextIndex >= static_cast<int>(m_builtPage.orderedButtons.size()))
	{
		nextIndex = 0;
	}

	FocusButton(nextIndex);
}

void CUIPageInstance::ConfirmFocused()
{
	if (m_focusIndex < 0 || m_focusIndex >= static_cast<int>(m_builtPage.orderedButtons.size()))
	{
		if (m_builtPage.defaultButton)
		{
			m_builtPage.defaultButton->Click();
		}
		return;
	}

	auto button = m_builtPage.orderedButtons[m_focusIndex].second;
	if (button)
	{
		button->Click();
	}
}

void CUIPageInstance::ActivateCancel()
{
	if (m_builtPage.cancelButton)
	{
		m_builtPage.cancelButton->Click();
	}
}

}