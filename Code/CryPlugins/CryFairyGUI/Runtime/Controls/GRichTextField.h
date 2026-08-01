#pragma once

#include "GTextField.h"
#include "../Text/UBBParser.h"

namespace Cry::FairyGUI
{
class CGRichTextField final : public CGTextField
{
public:
	explicit CGRichTextField(CUIContext& context)
		: CGTextField(context, EObjectType::RichText) { SetUBBEnabled(true); }
	~CGRichTextField() override { Dispose(); }

	void SetText(const char* text) override;
	const std::string& SourceText() const { return Text(); }
	const FUBBDocument& Document() const { return UBBDocument(); }
};
}
