#pragma once

#include "Runtime/Assets/UIBuiltPage.h"
#include <functional>
#include <string>

namespace CryUI
{

class IUIPagePresenter
{
public:
	virtual ~IUIPagePresenter() = default;

	virtual void Bind(FUIBuiltPage& page) = 0;

	virtual void OnPageShown() {}
	virtual void OnPageHidden() {}
	virtual void Tick(float deltaTime) { (void)deltaTime; }

	// =========================================================
	// 语义动作绑定通道
	// 适合 PauseMenu / ConfirmDialog 这类“宿主绑定动作”的页面
	// =========================================================
	virtual bool BindActionHandler(const std::string& key, const std::function<void()>& fn)
	{
		(void)key;
		(void)fn;
		return false;
	}

	// =========================================================
	// 语义数据更新通道
	// 适合 QuestPanel / HUDPanel 这类“宿主推送数据”的页面
	// =========================================================
	virtual bool SetStringValue(const std::string& key, const std::string& value)
	{
		(void)key;
		(void)value;
		return false;
	}

	virtual bool SetFloatValue(const std::string& key, float value)
	{
		(void)key;
		(void)value;
		return false;
	}
};

}