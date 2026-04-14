#pragma once

namespace CryUI
{

class CUIPageServices;

struct FUIPageContext
{
	CUIPageServices* services = nullptr;

	bool IsValid() const
	{
		return services != nullptr;
	}
};

}