#pragma once
#include <CrySystem/ISystem.h>
#include <Ultralight/Ultralight.h>
#include <Ultralight/Bitmap.h>
#include <AppCore/Platform.h>
#include <CryRenderer/ITexture.h>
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

	void Initial(int width, int height);
	void EnableInput(bool enable);
	void LoadUrl(const char* url);
	void LoadHTML(const char* html);
	void Resize(uint32_t width, uint32_t height);
	void Reload();
protected:
	void Init();
	void CreateView(int width, int height);
	void Shutdown();
	void Update(float dt);
	void CopyBitmapToTexture(ultralight::RefPtr<ultralight::Bitmap> bitMap);
	void RenderOneFrame();
	bool OnInputEvent(const SInputEvent& event) override;
	int CryKeyToUltralight(EKeyId key);

private:
	ITexture* m_tex;
	int m_height = 0;
	int m_width = 0;
	bool m_canInput = false;

	CUltralightCaptureFrameListener* m_UltralightCaptureFrameListener = nullptr;
	CUltralightRenderer*			 m_UltralightRenderer = nullptr;
};

}
