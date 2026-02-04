#pragma once
#include <CrySystem/ISystem.h>
#include <Ultralight/Ultralight.h>
#include <Ultralight/Bitmap.h>
#include <AppCore/Platform.h>
#include <CryInput/IInput.h>
#include "Plugin.h"
#include "ICryUltralightSystem.h"

class CUltralightCaptureFrameListener;
class CUltralightRenderer;

namespace CryUltralight
{

class CCryUltralightSystem
	: public IInputEventListener,
	  public ICryUltralightSystem
{
public:
	friend CPlugin_CryUltralight;

	virtual void Initial(int width, int height) override;
	virtual void EnableInput(bool enable) override;
	virtual CUltralightView* GetView() override { return mEnv->pUltralightView; };
protected:
	void CopyBitmapToTexture(ultralight::RefPtr<ultralight::Bitmap> bitMap);
	void RenderOneFrame();
	bool OnInputEvent(const SInputEvent& event) override;
	int CryKeyToUltralight(EKeyId key);

private:
	int m_height = 0;
	int m_width = 0;
	bool m_canInput = false;
};

}
