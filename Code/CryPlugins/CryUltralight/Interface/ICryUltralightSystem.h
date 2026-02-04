#pragma once

namespace CryUltralight
{
class ICUltralightView;

class ICryUltralightSystem
{
public:
	virtual void Initial(int width, int height) = 0;
	virtual void EnableInput(bool enable) = 0;
	virtual ICUltralightView* GetView() = 0;
};

}