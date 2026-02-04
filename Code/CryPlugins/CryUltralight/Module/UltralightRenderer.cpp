#include "StdAfx.h"
#include "UltralightRenderer.h"

namespace CryUltralight
{

void CUltralightRenderer::Initial()
{
	m_renderer = ultralight::Renderer::Create();
}

}

