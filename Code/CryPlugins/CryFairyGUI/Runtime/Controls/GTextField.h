#pragma once

#include "GObject.h"
#include "../Display/TextNode.h"
#include "../Text/UBBParser.h"

#include <unordered_map>

namespace Cry::FairyGUI
{
class CGTextField : public CGObject
{
public:
	explicit CGTextField(CUIContext& context, EObjectType type = EObjectType::Text);
	~CGTextField() override { Dispose(); }
	void SetText(const char* text) override;
	void RefreshLocalization();
	void SetSize(float width, float height) override;
	bool GetTextContentSize(float& outWidth, float& outHeight) const override;
	const std::string& Text() const { return m_text; }
	const std::string& GetText() const override { return m_text; }
	CTextNode* TextNode() const { return static_cast<CTextNode*>(m_displayObject.get()); }
	void SetTextFormat(std::string fontFamily, float fontSize, const FColor& color,
		uint8_t horizontalAlign, uint8_t verticalAlign, float letterSpacing,
		float lineSpacing, bool bold, bool italic, bool underline, bool singleLine);
	void SetFontSize(float size);
	void SetColor(const FColor& color);
	void SetOutlineColor(const FColor& color);
	const FColor& Color() const { return TextNode()->Color(); }
	void SetUBBEnabled(bool enabled);
	bool IsUBBEnabled() const { return m_ubbEnabled; }
	void SetAutoSize(uint8_t mode);
	uint8_t AutoSize() const { return m_autoSize; }
	void SetTextEffects(bool outline, const FColor& outlineColor, float outlineSize,
		bool shadow, const FColor& shadowColor, const FVec2& shadowOffset);
	void SetTemplateVariablesEnabled(bool enabled);
	bool TemplateVariablesEnabled() const { return m_templateVariablesEnabled; }
	void SetTemplateVariable(std::string name, std::string value);
	void ClearTemplateVariables();
	const FUBBDocument& UBBDocument() const { return m_ubbDocument; }

protected:
	void OnDispose() override;

private:
	struct FInlineObject
	{
		size_t runIndex = 0;
		std::unique_ptr<CGObject> object;
	};
	std::string ParseTemplate(const std::string& source) const;
	void RefreshText();
	void ReleaseInlineImages();
	void UpdateAutoSize();
	std::string m_text;
	std::string m_sourceText;
	std::unordered_map<std::string, std::string> m_templateVariables;
	FUBBDocument m_ubbDocument;
	std::vector<FTextureResourceHandle> m_inlineImages;
	std::vector<FInlineObject> m_inlineObjects;
	uint8_t m_autoSize = 0;
	bool m_ubbEnabled = false;
	bool m_templateVariablesEnabled = false;
	bool m_autoSizing = false;
};
}
