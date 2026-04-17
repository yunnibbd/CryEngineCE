#include "StdAfx.h"
#include "UIFontDebugFT.h"

#include "Rendering/UIFontService.h"

namespace CryUI
{

bool CUIFontDebugFT::Initialize(const char* cryPakFontPath)
{
	if (!cryPakFontPath || !cryPakFontPath[0])
	{
		return false;
	}

	if (!CUIFontService::Get().Initialize())
	{
		return false;
	}

	m_loadedFontPath = cryPakFontPath;

	const bool ok = CUIFontService::Get().RegisterFontFromFile(
		m_debugFontName,
		m_loadedFontPath);

	if (ok)
	{
		CryLogAlways("[CryUI][FTSmoke] Debug facade using UIFontService font: %s", m_loadedFontPath.c_str());
	}

	return ok;
}

void CUIFontDebugFT::Shutdown()
{
	m_loadedFontPath.clear();
}

bool CUIFontDebugFT::IsReady() const
{
	return !m_loadedFontPath.empty() && CUIFontService::Get().HasFont(m_debugFontName);
}

const std::string& CUIFontDebugFT::GetLoadedFontPath() const
{
	return m_loadedFontPath;
}

bool CUIFontDebugFT::DrawText(
	float x,
	float y,
	const char* utf8Text,
	float pixelSize,
	const FColor& color,
	const FRect* pClipRect)
{
	if (!IsReady() || !utf8Text || !utf8Text[0])
	{
		return false;
	}

	FUITextStyle style;
	style.fontName = m_debugFontName;
	style.fontSize = pixelSize;
	style.color = color;
	style.multiline = true;
	style.wrap = false;
	style.charWidthScale = 1.0f;
	style.proportional = true;

	CUIFontService::Get().DrawText(
		FRect(x, y, 100000.0f, 100000.0f),
		utf8Text,
		style,
		pClipRect);

	return true;
}

}