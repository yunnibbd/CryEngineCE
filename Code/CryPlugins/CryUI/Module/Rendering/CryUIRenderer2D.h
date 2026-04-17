#pragma once

#include "Rendering/IUIRenderer.h"

namespace CryUI
{

class CUIFontService;

class CCryUIRenderer2D final : public IUIRenderer
{
public:
	explicit CCryUIRenderer2D(CUIFontService* pFontService = nullptr);

	void SetFontService(CUIFontService* pFontService);

	virtual void Render(const FDrawList& drawList) override;

private:
	CUIFontService* m_pFontService = nullptr;
};

}