#include "StdAfx.h"
#include "UltralightView.h" 

namespace CryUltralight
{


void CUltralightView::Initial(ultralight::Renderer* renderer, int width, int height)
{
	ultralight::ViewConfig viewCfg;
	viewCfg.is_accelerated = false;
	viewCfg.is_transparent = true;

	m_view = renderer->CreateView(width, height, viewCfg, nullptr);
}

void CUltralightView::LoadUrl(const char* url)
{
	m_view->LoadURL(url);
}

void CUltralightView::LoadHTML(const char* html)
{
	m_view->LoadHTML(html);
}

void CUltralightView::Resize(uint32_t width, uint32_t height)
{
	m_view->Resize(width, height);
}

void CUltralightView::Reload()
{
	m_view->Reload();
}


}