#pragma once

#include "GComponent.h"

namespace Cry::FairyGUI
{
class CGTextField;

class CGLabel final : public CGComponent
{
public:
	explicit CGLabel(CUIContext& context) : CGComponent(context, EObjectType::Label) {}

	void SetText(const char* text) override;
	void SetIcon(const char* packageUrl) override;
	const std::string& GetText() const override;
	const std::string& GetIcon() const override;
	Format::TResult<void> SetupComponentExtension(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	Format::TResult<void> SetupComponentAfterAdd(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;

private:
	CGTextField* TitleTextField() const;
	CGObject* m_pTitleObject = nullptr;
	CGObject* m_pIconObject = nullptr;
	std::string m_text;
	std::string m_icon;
};
}
