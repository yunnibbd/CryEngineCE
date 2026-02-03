#pragma once
#include <stdint.h>

namespace CryUltralight
{

class ICryUltralightSystem
{
public:
	virtual void Initial(int width, int height) = 0;
	virtual void EnableInput(bool enable) = 0;
	virtual void LoadUrl(const char* url) = 0;
	virtual void LoadHTML(const char* html) = 0;
	virtual void Resize(uint32_t width, uint32_t height) = 0;
	virtual void Reload() = 0;
};

}