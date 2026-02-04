#pragma once
#include <Ultralight/Ultralight.h>
#include "ICUltralightView.h"

namespace CryUltralight
{

class CUltralightView
	: public ICUltralightView
{
public:
	virtual void Initial(ultralight::Renderer* renderer, int width, int height) override;
	virtual void LoadUrl(const char* url) override;
	virtual void LoadHTML(const char* html) override;
	virtual void Resize(uint32_t width, uint32_t height) override;
	virtual void Reload() override;

private:

	ultralight::RefPtr<ultralight::View>     m_view;
};

}
