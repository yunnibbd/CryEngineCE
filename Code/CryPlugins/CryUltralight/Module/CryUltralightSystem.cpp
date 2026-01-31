#include "StdAfx.h"
#include "CryUltralightSystem.h"
#include <CryRenderer/ITexture.h>
#include <CryRenderer/IRenderAuxGeom.h>

void CCryUltralightSystem::Init()
{
	ultralight::Config cfg;
	cfg.user_stylesheet = "body { background: purple; }";
	ultralight::Platform::instance().set_config(cfg);

	ultralight::Platform::instance().set_file_system(ultralight::GetPlatformFileSystem("E:/code/Cry/ultralight-free-sdk-1.4.0-win-x64/build/out/Samples/Sample2/assets"));
	ultralight::Platform::instance().set_font_loader(ultralight::GetPlatformFontLoader());
	ultralight::Platform::instance().set_logger(ultralight::GetDefaultLogger("ultralight.log"));

	m_renderer = ultralight::Renderer::Create();
}

void CCryUltralightSystem::CreateView(int width, int height)
{
	m_width = width;
	m_height = height;
	ultralight::ViewConfig viewCfg;
	viewCfg.is_accelerated = false;
	viewCfg.is_transparent = true;

	m_view = m_renderer->CreateView(width, height, viewCfg, nullptr);
	m_view->LoadHTML("<!DOCTYPE html><html style = 'height:100%;'><body style='height:100%;margin:0;background-color:rgba(0,0,0,0)'>/<div style='height:100%;display:flex;align-items:center;justify-content:center'><h1 style='color:yellow;'>hello world</h1></div></body></html>");
	//m_view->LoadURL("https://baidu.com");
}

void CCryUltralightSystem::Shutdown()
{
	m_view = nullptr;
	m_renderer = nullptr;
}

void CCryUltralightSystem::Update(float dt)
{
	m_renderer->Update();
}

void CCryUltralightSystem::CopyBitmapToTexture(ultralight::RefPtr<ultralight::Bitmap> bitmap)
{
	///
	/// Lock the Bitmap to retrieve the raw pixels.
	/// The format is BGRA, 8-bpp, premultiplied alpha.
	///
	void* pixels = bitmap->LockPixels();

	///
	/// Get the bitmap dimensions.
	///
	uint32_t width = bitmap->width();
	uint32_t height = bitmap->height();
	//uint32_t stride = bitmap->row_bytes();

	///
	/// Psuedo-code to upload our pixels to a GPU texture.
	///
	m_tex = gEnv->pRenderer->CreateTexture(
		"BitmapTexture",
		width,
		height,
		1,
		(unsigned char*)pixels,
		eTF_B8G8R8A8,
		FT_NOMIPS | FT_DONT_STREAM
	);

	///
	/// Unlock the Bitmap when we are done.
	///
	bitmap->UnlockPixels();
}

void CCryUltralightSystem::RenderOneFrame()
{
	///
	/// Notify the renderer that the physical display has refreshed and
	/// any active animations should be updated.
	///
	m_renderer->RefreshDisplay(0);

	///
	/// Render all active Views (this updates the Surface for each View).
	///
	m_renderer->Render();

	///
	/// Get the Surface as a BitmapSurface (the default implementation).
	///
	ultralight::BitmapSurface* surface = (ultralight::BitmapSurface*)(m_view->surface());

	///
	/// Check if our Surface is dirty (pixels have changed).
	///
	if (!surface->dirty_bounds().IsEmpty()) {
		if (m_tex != nullptr)
		{
			gEnv->pRenderer->RemoveTexture(m_tex->GetTextureID());
			m_tex = nullptr;
		}
		///
		/// Psuedo-code to upload Surface's bitmap to GPU texture.
		///
		CopyBitmapToTexture(surface->bitmap());

		///
		/// Clear the dirty bounds.
		///
		surface->ClearDirtyBounds();
	}
	IRenderAuxImage::Draw2dImage(
		0,
		0,
		static_cast<float>(m_width),
		static_cast<float>(m_height),
		m_tex->GetTextureID(),
		0.0f,
		1.0f,
		1.0f,
		0.0f,
		0.0f,
		1,
		1,
		1,
		1.0f,
		1
	);
}
