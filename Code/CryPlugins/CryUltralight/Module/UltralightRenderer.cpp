#include "StdAfx.h"
#include "UltralightRenderer.h"

namespace CryUltralight
{

void CUltralightRenderer::Initial()
{
	m_renderer = ultralight::Renderer::Create();
}

void CUltralightRenderer::Update()
{
	m_renderer->Update();
}

void CUltralightRenderer::RenderOneFrame()
{

}

}

