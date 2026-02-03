#pragma once
#include <CrySystem/ISystem.h>
#include <Ultralight/Ultralight.h>
#include <Ultralight/Bitmap.h>
#include <AppCore/Platform.h>
#include <CryRenderer/ITexture.h>
#include <CryInput/IInput.h>
#include "Plugin.h"

class CCryUltralightSystem
	: public IInputEventListener
{
public:
	friend CPlugin_CryUltralight;

	ultralight::RefPtr<ultralight::View> GetView() const { return m_view; }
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
	ultralight::RefPtr<ultralight::Renderer> m_renderer;
	ultralight::RefPtr<ultralight::View>     m_view;
	ITexture* m_tex;
	int m_height = 0;
	int m_width = 0;
	int m_mouseX = 0;
	int m_mouseY = 0;
};
