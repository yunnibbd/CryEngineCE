#pragma once

#include "ICUltralightJavaScript.h"
#include <Ultralight/Ultralight.h>
#include <functional>

namespace CryUltralight
{

class CUltralightView;

class CUltralightJavaScript 
	: public ultralight::LoadListener,
	  public ICUltralightJavaScript
{
public:
	virtual void Initial(CUltralightView* view) override;
	virtual void SetReadyCallBack(std::function<void()> cb) override;
	virtual string EvaluateScript(const char* script) override;
	
	virtual void OnDOMReady(
		ultralight::View* caller,
		uint64_t frame_id, 
		bool is_main_frame,
		const ultralight::String& url) override;

private:
	CUltralightView* m_pUltralightView = nullptr;
	std::function<void()> m_onDOMReadyCB;
};

}
