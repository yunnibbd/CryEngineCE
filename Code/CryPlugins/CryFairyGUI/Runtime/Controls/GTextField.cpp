#include "GTextField.h"

#include "GMovieClip.h"
#include "../Package/UIPackage.h"
#include "../Resources/PackageAssetProvider.h"

#include <algorithm>

namespace Cry::FairyGUI
{
CGTextField::CGTextField(CUIContext& context, EObjectType type)
	: CGObject(context, type, std::make_shared<CTextNode>(context.Services().pFontBackend))
{
}

void CGTextField::SetText(const char* text)
{
	m_sourceText = text != nullptr ? text : "";
	RefreshLocalization();
}

void CGTextField::RefreshLocalization()
{
	m_text = m_sourceText;
	if (Context().Services().pLocalization != nullptr)
	{
		std::string localized;
		if (Context().Services().pLocalization->Localize(m_sourceText.c_str(), localized))
			m_text = std::move(localized);
	}
	RefreshText();
}

void CGTextField::SetSize(float width, float height)
{
	CGObject::SetSize(width, height);
	if (!m_autoSizing && m_autoSize != 0) UpdateAutoSize();
}

bool CGTextField::GetTextContentSize(float& outWidth, float& outHeight) const
{
	FVec2 measured;
	if (!TextNode()->Measure(Size().x, measured))
	{
		outWidth = 0.0f;
		outHeight = 0.0f;
		return false;
	}
	outWidth = measured.x;
	outHeight = measured.y;
	return true;
}

void CGTextField::SetTextFormat(std::string fontFamily, float fontSize, const FColor& color,
	uint8_t horizontalAlign, uint8_t verticalAlign, float letterSpacing,
	float lineSpacing, bool bold, bool italic, bool underline, bool singleLine)
{
	TextNode()->SetFontFamily(std::move(fontFamily));
	TextNode()->SetFontSize(fontSize);
	TextNode()->SetColor(color);
	TextNode()->SetAlignment(horizontalAlign, verticalAlign);
	TextNode()->SetSpacing(letterSpacing, lineSpacing);
	TextNode()->SetStyle(bold, italic, underline, singleLine);
	if (!m_text.empty()) RefreshText();
}

void CGTextField::SetFontSize(float size)
{
	TextNode()->SetFontSize(size);
	if (!m_text.empty()) RefreshText();
	else UpdateAutoSize();
}

void CGTextField::SetColor(const FColor& color)
{
	TextNode()->SetColor(color);
	if (!m_text.empty() && m_ubbEnabled) RefreshText();
}

void CGTextField::SetOutlineColor(const FColor& color)
{
	TextNode()->SetOutline(TextNode()->OutlineEnabled(), color, TextNode()->OutlineSize());
}

void CGTextField::SetUBBEnabled(bool enabled)
{
	if (m_ubbEnabled == enabled) return;
	m_ubbEnabled = enabled;
	RefreshText();
}

void CGTextField::SetAutoSize(uint8_t mode)
{
	m_autoSize = mode <= 3 ? mode : 0;
	if (m_autoSize != 3) TextNode()->SetFontScale(1.0f);
	UpdateAutoSize();
}

void CGTextField::SetTextEffects(bool outline, const FColor& outlineColor, float outlineSize,
	bool shadow, const FColor& shadowColor, const FVec2& shadowOffset)
{
	TextNode()->SetOutline(outline, outlineColor, outlineSize);
	TextNode()->SetShadow(shadow, shadowColor, shadowOffset);
	UpdateAutoSize();
}

void CGTextField::SetTemplateVariablesEnabled(bool enabled)
{
	if (m_templateVariablesEnabled == enabled) return;
	m_templateVariablesEnabled = enabled;
	if (!enabled) m_templateVariables.clear();
	RefreshText();
}

void CGTextField::SetTemplateVariable(std::string name, std::string value)
{
	m_templateVariablesEnabled = true;
	m_templateVariables[std::move(name)] = std::move(value);
	RefreshText();
}

void CGTextField::ClearTemplateVariables()
{
	m_templateVariables.clear();
	RefreshText();
}

std::string CGTextField::ParseTemplate(const std::string& source) const
{
	std::string output;
	size_t cursor = 0;
	while (cursor < source.size())
	{
		const size_t open = source.find('{', cursor);
		if (open == std::string::npos)
		{
			output.append(source, cursor, std::string::npos);
			break;
		}
		if (open > cursor && source[open - 1] == '\\')
		{
			output.append(source, cursor, open - cursor - 1);
			output.push_back('{');
			cursor = open + 1;
			continue;
		}
		output.append(source, cursor, open - cursor);
		const size_t close = source.find('}', open + 1);
		if (close == std::string::npos)
		{
			output.append(source, open, std::string::npos);
			break;
		}
		if (close == open + 1)
		{
			output.append("{}");
			cursor = close + 1;
			continue;
		}
		const std::string tag = source.substr(open + 1, close - open - 1);
		const size_t equals = tag.find('=');
		const std::string name = tag.substr(0, equals);
		const auto found = m_templateVariables.find(name);
		if (found != m_templateVariables.end()) output += found->second;
		else if (equals != std::string::npos) output += tag.substr(equals + 1);
		cursor = close + 1;
	}
	return output;
}

void CGTextField::RefreshText()
{
	ReleaseInlineImages();
	const std::string displayText = m_templateVariablesEnabled ? ParseTemplate(m_text) : m_text;
	if (!m_ubbEnabled)
	{
		m_ubbDocument = {};
		TextNode()->SetText(displayText);
		UpdateAutoSize();
		return;
	}

	FUBBStyle baseStyle;
	baseStyle.color = Color();
	baseStyle.font = TextNode()->FontFamily();
	baseStyle.size = TextNode()->FontSize();
	m_ubbDocument = CUBBParser().Parse(displayText, baseStyle);
	TextNode()->SetText(m_ubbDocument.plainText);
	std::vector<FTextLayoutRun> runs;
	runs.reserve(m_ubbDocument.runs.size());
	for (const FUBBRun& source : m_ubbDocument.runs)
	{
		FTextLayoutRun run;
		run.text = source.type == EUBBRunType::Text ? source.text : std::string();
		run.style.fontFamily = source.style.font.empty()
			? TextNode()->FontFamily() : source.style.font;
		run.style.fontSize = source.style.size > 0.0f ? source.style.size : TextNode()->FontSize();
		run.style.color = source.style.color;
		run.style.bold = source.style.bold;
		run.style.italic = source.style.italic;
		run.style.underline = source.style.underline;
		if (source.type == EUBBRunType::Image)
		{
			std::string texturePath = source.text;
			FRect uv = { 0.0f, 0.0f, 1.0f, 1.0f };
			FVec2 imageSize = { run.style.fontSize, run.style.fontSize };
			bool canAcquire = true;
			bool hasInlineObject = false;
			if (source.text.compare(0, 5, "ui://") == 0 && PackageOwner() != nullptr)
			{
				canAcquire = false;
				CUIPackage* pPackage = nullptr;
				const Format::FPackageItem* pItem = nullptr;
				CPackageAssetProvider assets;
				if (assets.ResolveUrl(source.text, *PackageOwner(), pPackage, pItem))
				{
					if (pItem->type == Format::EWirePackageItemType::MovieClip)
					{
						auto movieClip = std::make_unique<CGMovieClip>(Context());
						if (pPackage == PackageOwner().get())
							movieClip->SetPackageOwner(PackageOwner());
						auto setup = movieClip->SetupResource(*pPackage, *pItem);
						if (setup)
						{
							imageSize = { static_cast<float>(pItem->width),
								static_cast<float>(pItem->height) };
							run.text = "\xef\xbf\xbc";
							run.inlineSize = imageSize;
							run.inlineDisplayObject = true;
							m_inlineObjects.push_back({ runs.size(), std::move(movieClip) });
							hasInlineObject = true;
						}
					}
					if (!hasInlineObject)
					{
						const Format::FAtlasSprite* pSprite = nullptr;
						const Format::FPackageItem* pAtlas = nullptr;
						if (assets.ResolveInlineImage(*pPackage, *pItem, pSprite, pAtlas,
							texturePath, imageSize)
							&& pAtlas->width > 0 && pAtlas->height > 0)
						{
							uv = CPackageAssetProvider::CalculateAtlasUv(*pSprite, *pAtlas);
							canAcquire = true;
						}
					}
				}
			}
			FTextureHandle texture = 0;
			FTextureResourceHandle resource;
			if (!hasInlineObject && canAcquire)
				resource = Context().Textures().Acquire(texturePath.c_str(), true, texture);
			if (resource.IsValid())
			{
				m_inlineImages.push_back(resource);
				run.text = "\xef\xbf\xbc";
				run.inlineTexture = texture;
				run.inlineUv = uv;
				run.inlineSize = imageSize;
			}
		}
		runs.push_back(std::move(run));
	}
	TextNode()->SetRichRuns(std::move(runs));
	for (const FInlineObject& inlineObject : m_inlineObjects)
		if (inlineObject.object)
			TextNode()->SetInlineDisplayObject(inlineObject.runIndex,
				inlineObject.object->DisplayObjectShared());
	UpdateAutoSize();
}

void CGTextField::UpdateAutoSize()
{
	if (m_autoSizing) return;
	if (m_autoSize == 0)
	{
		TextNode()->SetFontScale(1.0f);
		return;
	}
	if (m_autoSize == 3)
	{
		TextNode()->SetFontScale(1.0f);
		if (Size().x <= 0.0f || Size().y <= 0.0f) return;
		FVec2 measured;
		if (!TextNode()->Measure(Size().x, measured)) return;
		const auto fits = [this](const FVec2& value)
		{
			return value.x <= Size().x + 0.01f && value.y <= Size().y + 0.01f;
		};
		if (fits(measured)) return;
		float low = std::max(0.01f, std::min(1.0f, 1.0f / std::max(1.0f, TextNode()->FontSize())));
		float high = 1.0f;
		for (int iteration = 0; iteration < 14; ++iteration)
		{
			const float candidate = (low + high) * 0.5f;
			TextNode()->SetFontScale(candidate);
			if (TextNode()->Measure(Size().x, measured) && fits(measured)) low = candidate;
			else high = candidate;
		}
		TextNode()->SetFontScale(low);
		return;
	}
	TextNode()->SetFontScale(1.0f);
	FVec2 measured;
	const float maximumWidth = m_autoSize == 2 ? Size().x : 0.0f;
	if (!TextNode()->Measure(maximumWidth, measured)) return;
	m_autoSizing = true;
	if (m_autoSize == 1) CGObject::SetSize(measured.x, measured.y);
	else CGObject::SetSize(Size().x, measured.y);
	m_autoSizing = false;
}

void CGTextField::ReleaseInlineImages()
{
	TextNode()->ClearInlineDisplayObjects();
	m_inlineObjects.clear();
	for (FTextureResourceHandle& image : m_inlineImages) Context().Textures().Release(image);
	m_inlineImages.clear();
}

void CGTextField::OnDispose()
{
	ReleaseInlineImages();
}
}
