#pragma once

#include "Framework/SWidget.h"
#include "Widgets/SButton.h"

#include <string>
#include <unordered_map>
#include <vector>
#include <utility>

namespace CryUI
{

struct FUIBuiltPage
{
	TSharedPtr<SWidget> rootWidget;

	std::unordered_map<std::string, TSharedPtr<SWidget>> widgetsById;
	std::unordered_map<std::string, TSharedPtr<SButton>> buttonsByAction;

	std::vector<std::pair<std::string, TSharedPtr<SButton>>> orderedButtons;

	TSharedPtr<SButton> defaultButton;
	TSharedPtr<SButton> cancelButton;
};

}