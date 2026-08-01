#include "GButton.h"

#include "GImage.h"
#include "GLoader.h"
#include "GMovieClip.h"
#include "GTextField.h"
#include "../../Format/ByteBuffer.h"
#include "../../Format/FuiWireEnums.h"
#include "../Controller/Controller.h"

#include <cmath>
#include <cstring>

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f, ((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f, (color & 0xffu) / 255.0f };
}

void SetVisualColor(CGObject& object, const FColor& color)
{
	if (auto* pImage = dynamic_cast<CGImage*>(&object)) pImage->SetColor(color);
	else if (auto* pLoader = dynamic_cast<CGLoader*>(&object)) pLoader->ImageNode()->SetColor(color);
	else if (auto* pMovie = dynamic_cast<CGMovieClip*>(&object)) pMovie->SetColor(color);
}
}

void CGButton::SetText(const char* text)
{
	m_text = text != nullptr ? text : "";
	RefreshContent();
}

void CGButton::SetIcon(const char* packageUrl)
{
	m_icon = packageUrl != nullptr ? packageUrl : "";
	RefreshContent();
}

void CGButton::SetSelectedText(const char* text)
{
	m_selectedText = text != nullptr ? text : "";
	RefreshContent();
}

void CGButton::SetSelectedIcon(const char* packageUrl)
{
	m_selectedIcon = packageUrl != nullptr ? packageUrl : "";
	RefreshContent();
}

void CGButton::SetSelected(bool selected)
{
	if (m_mode == 0 || m_selected == selected) return;
	m_selected = selected;
	RefreshContent();
	SetCurrentState();
	if (m_pRelatedController != nullptr && Parent() != nullptr)
	{
		if (m_selected) m_pRelatedController->SetSelectedPageId(m_relatedPageId.c_str());
		else if (m_mode == 1 && m_pRelatedController->SelectedPageId() == m_relatedPageId)
		{
			const int32_t current = m_pRelatedController->SelectedIndex();
			if (m_pRelatedController->PageCount() > 1)
				m_pRelatedController->SetSelectedIndex(current == 0 ? 1 : 0);
		}
	}
}

void CGButton::RefreshContent()
{
	if (m_pTitleObject != nullptr)
		m_pTitleObject->SetText(m_selected && !m_selectedText.empty() ? m_selectedText.c_str() : m_text.c_str());
	if (m_pIconObject != nullptr)
		m_pIconObject->SetIcon(m_selected && !m_selectedIcon.empty() ? m_selectedIcon.c_str() : m_icon.c_str());
}

void CGButton::SetState(const char* page)
{
	if (m_pButtonController != nullptr && m_pButtonController->PageIndexByName(page) >= 0)
		m_pButtonController->SetSelectedPage(page, false);
	const bool pressed = std::strcmp(page, "down") == 0
		|| std::strcmp(page, "selectedOver") == 0
		|| std::strcmp(page, "selectedDisabled") == 0;
	if (m_downEffect == 1)
	{
		const float brightness = pressed ? m_downEffectValue : 1.0f;
		const FColor color = { brightness, brightness, brightness, 1.0f };
		for (size_t index = 0; index < ChildCount(); ++index)
		{
			CGObject* pChild = ChildAt(index);
			if (pChild != nullptr && dynamic_cast<CGTextField*>(pChild) == nullptr)
				SetVisualColor(*pChild, color);
		}
	}
	else if (m_downEffect == 2)
	{
		if (pressed && !m_downScaled)
		{
			m_downScaled = true;
			SetScale(Scale().x * m_downEffectValue, Scale().y * m_downEffectValue);
		}
		else if (!pressed && m_downScaled)
		{
			m_downScaled = false;
			SetScale(Scale().x / m_downEffectValue, Scale().y / m_downEffectValue);
		}
	}
}

void CGButton::SetCurrentState()
{
	if (IsGrayed() && m_pButtonController != nullptr
		&& m_pButtonController->PageIndexByName("disabled") >= 0)
		SetState(m_selected ? "selectedDisabled" : "disabled");
	else if (m_selected) SetState(m_over ? "selectedOver" : "down");
	else SetState(m_over ? "over" : "up");
}

Format::TResult<void> CGButton::SetupComponentExtension(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	m_pButtonController = FindController("button");
	m_pTitleObject = FindChildByName("title");
	m_pIconObject = FindChildByName("icon");
	if (m_pTitleObject != nullptr) m_text = m_pTitleObject->GetText();
	if (m_pIconObject != nullptr) m_icon = m_pIconObject->GetIcon();
	if (data.IsValid())
	{
		Format::CByteBuffer buffer(data);
		buffer.SetVersion(packageData.header.version);
		buffer.SetStringTable(&packageData.stringTable);
		auto mode = buffer.ReadU8();
		auto sound = buffer.ReadStringRef();
		auto volume = buffer.ReadF32();
		auto downEffect = buffer.ReadU8();
		auto downEffectValue = buffer.ReadF32();
		if (!mode || !sound || !volume || !downEffect || !downEffectValue)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, data.Offset(), "button extension is truncated"));
		if (mode.Value() > 2 || downEffect.Value() > 2 || !std::isfinite(volume.Value())
			|| volume.Value() < 0.0f || !std::isfinite(downEffectValue.Value())
			|| (downEffect.Value() != 0 && downEffectValue.Value() <= 0.0f))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "button extension values are invalid"));
		m_mode = mode.Value();
		m_sound = sound.TakeValue();
		m_soundVolume = volume.Value();
		m_downEffect = downEffect.Value();
		m_downEffectValue = downEffectValue.Value();
		if (m_downEffect == 2) SetPivot(0.5f, 0.5f, false);
	}
	if (!m_listenersInstalled)
	{
		AddEventListener(EFairyGuiEventId::Click, &OnClick, this);
		AddEventListener(EFairyGuiEventId::PointerDown, &OnPointerDown, this);
		AddEventListener(EFairyGuiEventId::PointerUp, &OnPointerUp, this);
		AddEventListener(EFairyGuiEventId::PointerEnter, &OnPointerEnter, this);
		AddEventListener(EFairyGuiEventId::PointerLeave, &OnPointerLeave, this);
		m_listenersInstalled = true;
	}
	SetCurrentState();
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGButton::SetupComponentAfterAdd(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	auto base = CGComponent::SetupComponentAfterAdd(data, packageData);
	if (!base)
	{
		base.Error().context.push_back("button component controller/property setup");
		return base;
	}
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 6);
	if (!found) return Format::TResult<void>::Failure(Format::MakeFuiError(
		Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "button block table is invalid"));
	if (!found.Value()) return Format::TResult<void>::Success();
	auto type = buffer.ReadU8();
	if (!type) return Format::TResult<void>::Failure(Format::MakeFuiError(
		Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "button object type is truncated"));
	if (type.Value() != static_cast<uint8_t>(Format::EWireObjectType::Button))
		return Format::TResult<void>::Success();
	auto title = buffer.ReadStringRef();
	auto selectedTitle = buffer.ReadStringRef();
	auto icon = buffer.ReadStringRef();
	auto selectedIcon = buffer.ReadStringRef();
	auto hasColor = buffer.ReadBool();
	if (!title || !selectedTitle || !icon || !selectedIcon || !hasColor)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "button setup is truncated"));
	if (!title.Value().empty()) m_text = title.TakeValue();
	if (!selectedTitle.Value().empty()) m_selectedText = selectedTitle.TakeValue();
	if (!icon.Value().empty()) m_icon = icon.TakeValue();
	if (!selectedIcon.Value().empty()) m_selectedIcon = selectedIcon.TakeValue();
	if (hasColor.Value())
	{
		auto color = buffer.ReadU32();
		if (!color) return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "button title color is truncated"));
		if (auto* pText = dynamic_cast<CGTextField*>(m_pTitleObject)) pText->SetColor(DecodeColor(color.Value()));
	}
	auto fontSize = buffer.ReadI32();
	auto relatedController = buffer.ReadI16();
	auto relatedPage = buffer.ReadStringRef();
	auto sound = buffer.ReadStringRef();
	auto hasVolume = buffer.ReadBool();
	if (!fontSize || !relatedController || !relatedPage || !sound || !hasVolume)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "button setup is truncated"));
	if (fontSize.Value() != 0)
		if (auto* pText = dynamic_cast<CGTextField*>(m_pTitleObject)) pText->SetFontSize(static_cast<float>(fontSize.Value()));
	if (relatedController.Value() >= 0 && Parent() != nullptr)
		m_pRelatedController = Parent()->ControllerAt(static_cast<size_t>(relatedController.Value()));
	m_relatedPageId = relatedPage.TakeValue();
	if (!sound.Value().empty()) m_sound = sound.TakeValue();
	if (hasVolume.Value())
	{
		auto volume = buffer.ReadF32();
		if (!volume) return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "button sound volume is truncated"));
		if (!std::isfinite(volume.Value()) || volume.Value() < 0.0f)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "button sound volume is invalid"));
		m_soundVolume = volume.Value();
	}
	auto selected = buffer.ReadBool();
	if (!selected) return Format::TResult<void>::Failure(Format::MakeFuiError(
		Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "button selected state is truncated"));
	if (m_mode != 0) m_selected = selected.Value();
	RefreshContent();
	SetCurrentState();
	return Format::TResult<void>::Success();
}

void CGButton::HandleControllerChanged(CController& controller)
{
	CGComponent::HandleControllerChanged(controller);
	if (&controller == m_pRelatedController)
		SetSelected(m_relatedPageId == controller.SelectedPageId());
}

void CGButton::OnClick(SFairyGuiEvent& event, void* pUserData)
{
	auto* button = static_cast<CGButton*>(pUserData);
	if (!button->m_sound.empty() && button->Context().Services().pAudioBackend != nullptr)
		button->Context().Services().pAudioBackend->Play(button->m_sound.c_str(), button->m_soundVolume);
	if (button->m_mode == 1)
	{
		button->SetSelected(!button->m_selected);
		button->DispatchEvent(EFairyGuiEventId::Changed);
	}
	else if (button->m_mode == 2 && !button->m_selected)
	{
		button->SetSelected(true);
		button->DispatchEvent(EFairyGuiEventId::Changed);
	}
	else if (button->m_mode == 0 && button->m_pRelatedController != nullptr)
		button->m_pRelatedController->SetSelectedPageId(button->m_relatedPageId.c_str());
	(void)event;
}

void CGButton::OnPointerDown(SFairyGuiEvent& event, void* pUserData)
{
	auto* button = static_cast<CGButton*>(pUserData);
	button->m_down = true;
	if (button->m_mode == 0) button->SetState("down");
	(void)event;
}

void CGButton::OnPointerUp(SFairyGuiEvent& event, void* pUserData)
{
	auto* button = static_cast<CGButton*>(pUserData);
	button->m_down = false;
	button->SetCurrentState();
	(void)event;
}

void CGButton::OnPointerEnter(SFairyGuiEvent& event, void* pUserData)
{
	auto* button = static_cast<CGButton*>(pUserData);
	button->m_over = true;
	if (!button->m_down) button->SetCurrentState();
	(void)event;
}

void CGButton::OnPointerLeave(SFairyGuiEvent& event, void* pUserData)
{
	auto* button = static_cast<CGButton*>(pUserData);
	button->m_over = false;
	if (!button->m_down) button->SetCurrentState();
	(void)event;
}
}
