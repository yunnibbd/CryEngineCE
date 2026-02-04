#include "StdAfx.h"
#include "CryUltralightSystem.h"
#include <CryRenderer/ITexture.h>
#include <CryInput/IHardwareMouse.h>
#include <CryRenderer/IRenderAuxGeom.h>
#include "UltralightCaptureFrameListener.h"
#include "UltralightRenderer.h"

namespace CryUltralight
{

void CCryUltralightSystem::Initial(int width, int height)
{
	Init();
	CreateView(width, height);
}

void CCryUltralightSystem::EnableInput(bool enable)
{
	if (!gEnv->pInput)
		return;
	if (enable && m_canInput)
		return;
	if (!enable && !m_canInput)
		return;
	if (enable)
	{
		gEnv->pInput->AddEventListener(this);
	}
	else
	{
		gEnv->pInput->RemoveEventListener(this);
	}
	m_canInput = enable;
}

void CCryUltralightSystem::LoadUrl(const char* url)
{
	if (!m_view)
		return;
	m_view->LoadURL(url);
}

void CCryUltralightSystem::LoadHTML(const char* html)
{
	if (!m_view)
		return;
	m_view->LoadHTML(html);
}

void CCryUltralightSystem::Resize(uint32_t width, uint32_t height)
{
	if (!m_view)
		return;
	m_view->Resize(width, height);
	m_width = width;
	m_height = height;
}

void CCryUltralightSystem::Reload()
{
	if (!m_view)
		return;
	m_view->Reload();
}

void CCryUltralightSystem::Init()
{
	ultralight::Config cfg;
	cfg.user_stylesheet = "body { background: transparent; }";
	ultralight::Platform::instance().set_config(cfg);

	ultralight::Platform::instance().set_file_system(ultralight::GetPlatformFileSystem("E:/code/Cry/ultralight-free-sdk-1.4.0-win-x64/build/out/Samples/Sample2/assets"));
	ultralight::Platform::instance().set_font_loader(ultralight::GetPlatformFontLoader());
	ultralight::Platform::instance().set_logger(ultralight::GetDefaultLogger("ultralight.log"));
	
	m_UltralightCaptureFrameListener = new CUltralightCaptureFrameListener();
	m_UltralightCaptureFrameListener->Initial();

	m_UltralightRenderer = new CUltralightRenderer();
	m_UltralightRenderer->Initial();
}

void CCryUltralightSystem::CreateView(int width, int height)
{
	m_width = width;
	m_height = height;
	ultralight::ViewConfig viewCfg;
	viewCfg.is_accelerated = false;
	viewCfg.is_transparent = true;

	m_view = m_renderer->CreateView(width, height, viewCfg, nullptr);
	//m_view->LoadHTML("<!DOCTYPE html><html style = 'height:100%;'><body style='height:100%;margin:0;background-color:rgba(0,0,0,0)'>/<div style='height:100%;display:flex;align-items:center;justify-content:center'><h1 style='color:yellow;'>hello world</h1></div></body></html>");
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

bool CCryUltralightSystem::OnInputEvent(const SInputEvent& e)
{
	CRY_ASSERT(m_view, "not initial view!");
	// ----------------------------
	// Mouse
	// ----------------------------
	if (e.deviceType == eIDT_Mouse)
	{
		// Mouse Move
		if (e.keyId == eKI_MouseX || e.keyId == eKI_MouseY)
		{
			ultralight::MouseEvent evt;
			evt.type = ultralight::MouseEvent::kType_MouseMoved;
			float posX = 0;
			float posY = 0;
			gEnv->pHardwareMouse->GetHardwareMouseClientPosition(&posX, &posY);
			evt.x = (int)posX;
			evt.y = (int)posY;
			m_view->FireMouseEvent(evt);
			return false;
		}

		// Mouse Buttons
		if (e.keyId == eKI_Mouse1 ||
			e.keyId == eKI_Mouse2 ||
			e.keyId == eKI_Mouse3)
		{
			ultralight::MouseEvent evt;
			evt.type = (e.state == eIS_Pressed)
				? ultralight::MouseEvent::kType_MouseDown
				: ultralight::MouseEvent::kType_MouseUp;

			if (e.keyId == eKI_Mouse1)
				evt.button = ultralight::MouseEvent::kButton_Left;
			else if (e.keyId == eKI_Mouse2)
				evt.button = ultralight::MouseEvent::kButton_Right;
			else
				evt.button = ultralight::MouseEvent::kButton_Middle;

			float posX = 0;
			float posY = 0;
			gEnv->pHardwareMouse->GetHardwareMouseClientPosition(&posX, &posY);
			evt.x = (int)posX;
			evt.y = (int)posY;
			m_view->FireMouseEvent(evt);
			return false;
		}

		// Mouse Wheel
		if (e.keyId == eKI_MouseWheelUp ||
			e.keyId == eKI_MouseWheelDown)
		{
			ultralight::ScrollEvent evt;
			evt.type = ultralight::ScrollEvent::kType_ScrollByPixel;
			evt.delta_x = 0;
			evt.delta_y = e.value * 120;
			m_view->FireScrollEvent(evt);
			return false;
		}
	}

	// ----------------------------
	// Keyboard
	// ----------------------------
	if (e.deviceType == eIDT_Keyboard)
	{
		// Key down / up
		ultralight::KeyEvent evt;
		if (e.state == eIS_Pressed)
		{
			ultralight::KeyEvent evt;
			evt.type = ultralight::KeyEvent::kType_Char;
			evt.text = e.keyName.c_str();
			m_view->FireKeyEvent(evt);
		}
		return false;
	}

	return false;
}

int CCryUltralightSystem::CryKeyToUltralight(EKeyId key)
{
	switch (key)
	{
	case eKI_Backspace: return ultralight::KeyCodes::GK_BACK;
	case eKI_Enter:     return ultralight::KeyCodes::GK_RETURN;
	case eKI_Tab:       return ultralight::KeyCodes::GK_TAB;
	case eKI_Escape:    return ultralight::KeyCodes::GK_ESCAPE;

	case eKI_Left:      return ultralight::KeyCodes::GK_LEFT;
	case eKI_Right:     return ultralight::KeyCodes::GK_RIGHT;
	case eKI_Up:        return ultralight::KeyCodes::GK_UP;
	case eKI_Down:      return ultralight::KeyCodes::GK_DOWN;

	case eKI_LShift:
	case eKI_RShift:    return ultralight::KeyCodes::GK_SHIFT;
	case eKI_LCtrl:
	case eKI_RCtrl:     return ultralight::KeyCodes::GK_CONTROL;
	case eKI_LAlt:
	case eKI_RAlt:      return ultralight::KeyCodes::GK_MENU;
	default:
		break;
	}
	return 0;
}

}
