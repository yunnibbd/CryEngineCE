#pragma once
#include <Ultralight/Ultralight.h>

namespace CryUltralight
{

class CUltralightRenderer
{
public:
	void Initial();

private:
	ultralight::RefPtr<ultralight::Renderer> m_renderer;
};

}
