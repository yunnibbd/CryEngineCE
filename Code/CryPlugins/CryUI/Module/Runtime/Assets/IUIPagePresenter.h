#pragma once

#include "Runtime/Assets/UIBuiltPage.h"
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
};

}