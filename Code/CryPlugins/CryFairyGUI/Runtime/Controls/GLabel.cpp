#include "GLabel.h"

#include "GTextField.h"
#include "GTextInput.h"
#include "../../Format/ByteBuffer.h"
#include "../../Format/FuiWireEnums.h"

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f, ((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f, (color & 0xffu) / 255.0f };
}
}

void CGLabel::SetText(const char* text)
{
	m_text = text != nullptr ? text : "";
	if (m_pTitleObject != nullptr) m_pTitleObject->SetText(m_text.c_str());
}

void CGLabel::SetIcon(const char* packageUrl)
{
	m_icon = packageUrl != nullptr ? packageUrl : "";
	if (m_pIconObject != nullptr) m_pIconObject->SetIcon(m_icon.c_str());
}

const std::string& CGLabel::GetText() const
{
	return m_pTitleObject != nullptr ? m_pTitleObject->GetText() : m_text;
}

const std::string& CGLabel::GetIcon() const
{
	return m_pIconObject != nullptr ? m_pIconObject->GetIcon() : m_icon;
}

CGTextField* CGLabel::TitleTextField() const
{
	return dynamic_cast<CGTextField*>(m_pTitleObject);
}

Format::TResult<void> CGLabel::SetupComponentExtension(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	(void)data;
	(void)packageData;
	m_pTitleObject = FindChildByName("title");
	m_pIconObject = FindChildByName("icon");
	if (m_pTitleObject != nullptr) m_text = m_pTitleObject->GetText();
	if (m_pIconObject != nullptr) m_icon = m_pIconObject->GetIcon();
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGLabel::SetupComponentAfterAdd(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	auto base = CGComponent::SetupComponentAfterAdd(data, packageData);
	if (!base) return base;
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 6);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto type = buffer.ReadU8();
	auto title = buffer.ReadStringRef();
	auto icon = buffer.ReadStringRef();
	auto hasColor = buffer.ReadBool();
	if (!type || !title || !icon || !hasColor)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "label setup is truncated"));
	if (type.Value() != static_cast<uint8_t>(Format::EWireObjectType::Label))
		return Format::TResult<void>::Success();
	if (!title.Value().empty()) SetText(title.Value().c_str());
	if (!icon.Value().empty()) SetIcon(icon.Value().c_str());
	if (hasColor.Value())
	{
		auto color = buffer.ReadU32();
		if (!color) return Format::TResult<void>::Failure(color.Error());
		if (CGTextField* pText = TitleTextField()) pText->SetColor(DecodeColor(color.Value()));
	}
	auto fontSize = buffer.ReadI32();
	if (!fontSize) return Format::TResult<void>::Failure(fontSize.Error());
	if (fontSize.Value() != 0)
		if (CGTextField* pText = TitleTextField()) pText->SetFontSize(static_cast<float>(fontSize.Value()));
	auto hasInputSetup = buffer.ReadBool();
	if (!hasInputSetup) return Format::TResult<void>::Failure(hasInputSetup.Error());
	if (hasInputSetup.Value())
	{
		auto prompt = buffer.ReadStringRef();
		auto restrictText = buffer.ReadStringRef();
		auto maximumLength = buffer.ReadI32();
		auto keyboardType = buffer.ReadI32();
		auto password = buffer.ReadBool();
		if (!prompt || !restrictText || !maximumLength || !keyboardType || !password)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "label input setup is truncated"));
		if (maximumLength.Value() < 0 || keyboardType.Value() < 0)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "label input limits are invalid"));
		if (auto* pInput = dynamic_cast<CGTextInput*>(m_pTitleObject))
		{
			if (!prompt.Value().empty()) pInput->SetPrompt(prompt.TakeValue());
			if (!restrictText.Value().empty()) pInput->SetRestrict(restrictText.TakeValue());
			if (maximumLength.Value() != 0) pInput->SetMaxLength(static_cast<size_t>(maximumLength.Value()));
			if (keyboardType.Value() != 0) pInput->SetKeyboardType(keyboardType.Value());
			pInput->SetPassword(password.Value());
		}
	}
	return Format::TResult<void>::Success();
}
}
