#pragma once
#include <Ultralight/Ultralight.h>

namespace CryUltralight
{

class CUltralightView
{
public:
	void Initial(ultralight::Renderer* renderer);

private:

	ultralight::RefPtr<ultralight::View>     m_view;
};

}
