#pragma once

#include "Runtime/Assets/UIPageAsset.h"
#include "Runtime/Assets/UIBuiltPage.h"
#include "Runtime/Assets/IUIPagePresenter.h"
#include "Runtime/Assets/UIPageBuilder.h"
#include "Runtime/Assets/UIPageRepository.h"
#include "Runtime/Assets/UIPresenterRegistry.h"

#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Widgets/SProgressBar.h"

#include <functional>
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

	// =========================================================
	// 页面级显隐
	// =========================================================
	bool SetRootVisible(bool visible);
	bool IsRootVisible() const;

	// =========================================================
	// Presenter 语义通道
	// =========================================================
	bool BindPresenterAction(const std::string& key, const std::function<void()>& fn);
	bool SetPresenterString(const std::string& key, const std::string& value);
	bool SetPresenterFloat(const std::string& key, float value);

	// =========================================================
	// 通用查找
	// =========================================================
	TSharedPtr<SWidget> FindWidgetById(const std::string& id) const;
	TSharedPtr<SButton> FindButtonByAction(const std::string& action) const;

	// =========================================================
	// 类型化查找助手
	// =========================================================
	TSharedPtr<STextBlock> FindTextBlockById(const std::string& id) const;
	TSharedPtr<SProgressBar> FindProgressBarById(const std::string& id) const;
	TSharedPtr<SButton> FindButtonById(const std::string& id) const;

	// =========================================================
	// 安全更新助手
	// =========================================================
	bool SetVisibleById(const std::string& id, bool visible);
	bool SetTextById(const std::string& id, const std::string& text);
	bool SetProgressById(const std::string& id, float value);

	// =========================================================
	// 事件 / 动作助手
	// =========================================================
	bool BindAction(const std::string& action, const std::function<void()>& fn);
	bool ClickAction(const std::string& action);

	// =========================================================
	// 导航 / 语义
	// =========================================================
	TSharedPtr<SButton> GetFocusedButton() const;

	void ClearNavigation();
	void FocusButton(int index);
	void FocusDefaultButton();
	void MoveFocus(int delta);
	void ConfirmFocused();
	void ActivateCancel();

private:
	int FindButtonIndex(const TSharedPtr<SButton>& button) const;

	template<typename TWidget>
	TSharedPtr<TWidget> FindWidgetByIdAs(const std::string& id) const
	{
		auto it = m_builtPage.widgetsById.find(id);
		if (it == m_builtPage.widgetsById.end() || !it->second)
		{
			return nullptr;
		}

		return std::static_pointer_cast<TWidget>(it->second);
	}

private:
	FUIPageAsset m_asset;
	FUIBuiltPage m_builtPage;
	std::unique_ptr<IUIPagePresenter> m_presenter;
	int m_focusIndex = -1;
};

}