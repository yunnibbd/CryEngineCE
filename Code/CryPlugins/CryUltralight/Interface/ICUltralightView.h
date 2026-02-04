#pragma once
#include <Ultralight/Ultralight.h>

namespace CryUltralight
{

class ICUltralightView
{
public:
	virtual void Initial(ultralight::Renderer* renderer, int width, int height) = 0;
	virtual void LoadUrl(const char* url) = 0;
	virtual void LoadHTML(const char* html) = 0;
	virtual void Resize(uint32_t width, uint32_t height) = 0;
	virtual void Reload() = 0;
};

}
