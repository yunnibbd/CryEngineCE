#include "StdAfx.h"
#include "UltralightCaptureFrameListener.h"

namespace CryUltralight
{

void CUltralightCaptureFrameListener::Initial()
{
	gEnv->pRenderer->RegisterCaptureFrame(this);
}

bool CUltralightCaptureFrameListener::OnNeedFrameData(unsigned char*& pConvertedTextureBuf)
{
	return true;
}

void CUltralightCaptureFrameListener::OnFrameCaptured(void)
{

}

int  CUltralightCaptureFrameListener::OnGetFrameWidth(void)
{
	return 0;
}

int  CUltralightCaptureFrameListener::OnGetFrameHeight(void)
{
	return 0;
}

int  CUltralightCaptureFrameListener::OnCaptureFrameBegin(int* pTexHandle)
{
	return 1;
}


}
