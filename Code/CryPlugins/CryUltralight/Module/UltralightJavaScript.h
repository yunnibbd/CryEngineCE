#pragma once

#include <Ultralight/Ultralight.h>

namespace CryUltralight
{

class CUltralightView;

class CUltralightJavaScript 
	: public ultralight::LoadListener
{
public:
	void Initial(CUltralightView* view);

	virtual void OnDOMReady(
		ultralight::View* caller,
		uint64_t frame_id, 
		bool is_main_frame,
		const ultralight::String& url) override;

private:
	CUltralightView* m_pUltralightView = nullptr;
};

}
