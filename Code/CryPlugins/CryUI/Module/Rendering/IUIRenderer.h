#pragma once

#include "Core/UIDrawList.h"

namespace CryUI
{

class IUIRenderer
{
public:
	virtual ~IUIRenderer() = default;
	virtual void Render(const FDrawList& drawList) = 0;
};

}