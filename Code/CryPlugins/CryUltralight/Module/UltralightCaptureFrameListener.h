#pragma once
#include <CryRenderer/IRenderer.h>

namespace CryUltralight
{

class CUltralightCaptureFrameListener
	: public ICaptureFrameListener
{
public:
	virtual bool OnNeedFrameData(unsigned char*& pConvertedTextureBuf) override;
	virtual void OnFrameCaptured(void) override;
	virtual int  OnGetFrameWidth(void) override;
	virtual int  OnGetFrameHeight(void) override;
	virtual int  OnCaptureFrameBegin(int* pTexHandle) override;
};

}
