#include "StdAfx.h"
#include "UIPageInstance.h"

namespace CryUI
{

bool CUIPageInstance::Build(
	const std::string& pageId,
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

	m_presenter = presenterRegistry.CreatePresenter(pageId);
	if (m_presenter)
	{
		m_presenter->Bind(m_builtPage);
	}

	return true;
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