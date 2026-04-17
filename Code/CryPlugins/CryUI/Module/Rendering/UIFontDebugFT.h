#pragma once

#include "Core/UITypes.h"
#include "Core/UIGeometry.h"

#include <string>

namespace CryUI
{

class CUIFontDebugFT
{
public:
	CUIFontDebugFT() = default;
	~CUIFontDebugFT() = default;

	CUIFontDebugFT(const CUIFontDebugFT&) = delete;
	CUIFontDebugFT& operator=(const CUIFontDebugFT&) = delete;

	bool Initialize(const char* cryPakFontPath);
	void Shutdown();

	bool IsReady() const;
	const std::string& GetLoadedFontPath() const;

	bool DrawText(
		float x,
		float y,
		const char* utf8Text,
		float pixelSize,
		const FColor& color,
		const FRect* pClipRect = nullptr);

private:
	std::string m_loadedFontPath;
	std::string m_debugFontName = "__CryUI_DebugFT";
};

}