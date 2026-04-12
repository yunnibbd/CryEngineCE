#pragma once

#include "Rendering/IUIRenderer.h"

struct IFFont;

namespace CryUI
{

class CCrySimpleUIRenderer final : public IUIRenderer
{
public:
	CCrySimpleUIRenderer() = default;

	void SetDefaultFont(IFFont* pFont)
	{
		m_pDefaultFont = pFont;
	}

	virtual void Render(const FDrawList& drawList) override;

private:
	IFFont* m_pDefaultFont = nullptr;
};

}