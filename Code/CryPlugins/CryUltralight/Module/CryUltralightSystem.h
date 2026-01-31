#pragma once
#include <CrySystem/ISystem.h>
#include <Ultralight/Ultralight.h>
#include <Ultralight/Bitmap.h>
#include <AppCore/Platform.h>
#include <CryRenderer/ITexture.h>

class CCryUltralightSystem
{
public:
	void Init();
	void CreateView(int width, int height);
	void Shutdown();
	void Update(float dt);
	void CopyBitmapToTexture(ultralight::RefPtr<ultralight::Bitmap> bitMap);
	void RenderOneFrame();

	ultralight::RefPtr<ultralight::View> GetView() const { return m_view; }

private:
	ultralight::RefPtr<ultralight::Renderer> m_renderer;
	ultralight::RefPtr<ultralight::View>     m_view;
	ITexture* m_tex;
	int m_height = 0;
	int m_width = 0;
};
