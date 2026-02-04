#pragma once
#include <Ultralight/Ultralight.h>
#include <CryRenderer/ITexture.h>

namespace CryUltralight
{

class CUltralightRenderer
{
public:
	inline void Initial();

	inline void Update();

	void RenderOneFrame();

	ultralight::Renderer* GetRenderer() { return m_renderer.get(); }
private:
	ultralight::RefPtr<ultralight::Renderer> m_renderer;
	ITexture* m_tex;
};

}
