#pragma once

#include "Runtime/Assets/UIPageAsset.h"
#include "Runtime/Assets/UIBuiltPage.h"
#include "Runtime/Assets/IUIPagePresenter.h"
#include "Runtime/Assets/UIPageBuilder.h"
#include "Runtime/Assets/UIPageRepository.h"
#include "Runtime/Assets/UIPresenterRegistry.h"

#include <memory>
#include <string>

namespace CryUI
{

class CUIPageInstance
{
public:
	bool Build(
		const std::string& pageId,
		const CUIPageAssetRepository& assetRepository,
		const CUIPresenterRegistry& presenterRegistry,
		CUIPageBuilder& builder);

	void Reset();

	void Tick(float deltaTime);

	void OnShown();
	void OnHidden();

	bool IsValid() const
	{
		return m_builtPage.rootWidget != nullptr;
	}

	const std::string& GetPageId() const
	{
		return m_asset.pageId;
	}

	const FUIPageAsset& GetAsset() const
	{
		return m_asset;
	}

	FUIBuiltPage& GetBuiltPage()
	{
		return m_builtPage;
	}

	const FUIBuiltPage& GetBuiltPage() const
	{
		return m_builtPage;
	}

	TSharedPtr<SWidget> GetRootWidget() const
	{
		return m_builtPage.rootWidget;
	}

	TSharedPtr<SButton> GetFocusedButton() const;

	void ClearNavigation();
	void FocusButton(int index);
	void FocusDefaultButton();
	void MoveFocus(int delta);
	void ConfirmFocused();
	void ActivateCancel();

private:
	int FindButtonIndex(const TSharedPtr<SButton>& button) const;

private:
	FUIPageAsset m_asset;
	FUIBuiltPage m_builtPage;
	std::unique_ptr<IUIPagePresenter> m_presenter;
	int m_focusIndex = -1;
};

}