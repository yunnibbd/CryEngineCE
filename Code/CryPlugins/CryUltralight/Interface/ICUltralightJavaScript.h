#pragma once
#include <functional>
#include <CryString/CryString.h>

namespace CryUltralight
{

class CUltralightView;

class ICUltralightJavaScript
{
public:
	virtual void Initial(CUltralightView* view) = 0;
	virtual void SetReadyCallBack(std::function<void()> cb) = 0;
	virtual string EvaluateScript(const char* script) = 0;
};

}
