#include "GSlider.h"

#include "../../Format/ByteBuffer.h"
#include "../../Format/FuiWireEnums.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Cry::FairyGUI
{
void CGSlider::SetSize(float width, float height)
{
	CGProgressBar::SetSize(width, height);
	UpdateSliderVisual();
}

void CGSlider::SetValue(double value)
{
	m_value = value;
	UpdateSliderVisual();
}

void CGSlider::UpdateSliderVisual()
{
	UpdateVisual(m_value);
	// FairyGUI slider skins bind the grip to the changing edge of "bar" or
	// "bar_v" with a right-right/bottom-bottom relation.  Moving the grip here
	// as well applies the progress delta twice and pulls a 50% grip back to the
	// start of its track.  Resolve the exported relations immediately instead.
	ResolveRelations();
}

void CGSlider::FormatTitle(double displayValue, float percent, char* buffer, size_t bufferSize) const
{
	if (m_titleType == 2)
		std::snprintf(buffer, bufferSize, "%.6g", displayValue);
	else if (m_titleType == 3)
		std::snprintf(buffer, bufferSize, "%.6g", m_maximum);
	else
		CGProgressBar::FormatTitle(displayValue, percent, buffer, bufferSize);
}

void CGSlider::UpdateWithPercent(float percent, bool manual)
{
	percent = std::max(0.0f, std::min(1.0f, percent));
	if (m_reverse) percent = 1.0f - percent;
	double value = m_minimum + (m_maximum - m_minimum) * percent;
	if (m_wholeNumbers) value = std::round(value);
	if (manual && value != m_value)
	{
		m_value = value;
		UpdateSliderVisual();
		DispatchEvent(EFairyGuiEventId::Changed);
	}
	else
	{
		m_value = value;
		UpdateSliderVisual();
	}
}

Format::TResult<void> CGSlider::SetupComponentExtension(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	auto base = CGProgressBar::SetupComponentExtension(data, packageData);
	if (!base) return base;
	if (data.IsValid() && packageData.header.version >= 2)
	{
		Format::CByteBuffer buffer(data);
		buffer.SetVersion(packageData.header.version);
		buffer.SetStringTable(&packageData.stringTable);
		if (!buffer.Skip(2))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, data.Offset(), "slider extension is truncated"));
		auto wholeNumbers = buffer.ReadBool();
		auto changeOnClick = buffer.ReadBool();
		if (!wholeNumbers || !changeOnClick)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "slider extension is truncated"));
		m_wholeNumbers = wholeNumbers.Value();
		m_changeOnClick = changeOnClick.Value();
	}
	m_pGripObject = FindChildByName("grip");
	if (!m_listenersInstalled)
	{
		AddEventListener(EFairyGuiEventId::PointerDown, &OnPointerDown, this);
		if (m_pGripObject != nullptr)
		{
			m_pGripObject->AddEventListener(EFairyGuiEventId::PointerDown, &OnGripPointerDown, this);
			m_pGripObject->AddEventListener(EFairyGuiEventId::PointerMove, &OnGripPointerMove, this);
			m_pGripObject->AddEventListener(EFairyGuiEventId::PointerUp, &OnGripPointerUp, this);
		}
		m_listenersInstalled = true;
	}
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGSlider::SetupComponentAfterAdd(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	auto base = CGComponent::SetupComponentAfterAdd(data, packageData);
	if (!base) return base;
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 6);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) { UpdateSliderVisual(); return Format::TResult<void>::Success(); }
	auto type = buffer.ReadU8();
	if (!type) return Format::TResult<void>::Failure(type.Error());
	if (type.Value() != static_cast<uint8_t>(Format::EWireObjectType::Slider))
	{
		UpdateSliderVisual();
		return Format::TResult<void>::Success();
	}
	auto value = buffer.ReadI32();
	auto maximum = buffer.ReadI32();
	if (!value || !maximum)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "slider setup is truncated"));
	m_value = value.Value();
	m_maximum = maximum.Value();
	if (packageData.header.version >= 2)
	{
		auto minimum = buffer.ReadI32();
		if (!minimum) return Format::TResult<void>::Failure(minimum.Error());
		m_minimum = minimum.Value();
	}
	UpdateSliderVisual();
	return Format::TResult<void>::Success();
}

void CGSlider::OnPointerDown(SFairyGuiEvent& event, void* pUserData)
{
	auto* slider = static_cast<CGSlider*>(pUserData);
	if (!slider->m_changeOnClick || slider->m_pGripObject == nullptr || event.target == slider->m_pGripObject->GetHandle())
		return;
	const FVec2 gripLocal = slider->m_pGripObject->DisplayObject()->GlobalToLocal(
		{ event.stageX, event.stageY });
	const float logicalPercent = slider->NormalizedValue(slider->m_value);
	float percent = slider->m_reverse ? 1.0f - logicalPercent : logicalPercent;
	if (slider->m_pHorizontalBar != nullptr && slider->m_barMaximumWidth > 0.0f)
		percent += gripLocal.x / slider->m_barMaximumWidth;
	else if (slider->m_pVerticalBar != nullptr && slider->m_barMaximumHeight > 0.0f)
		percent += gripLocal.y / slider->m_barMaximumHeight;
	slider->UpdateWithPercent(percent, true);
}

void CGSlider::OnGripPointerDown(SFairyGuiEvent& event, void* pUserData)
{
	auto* slider = static_cast<CGSlider*>(pUserData);
	slider->m_dragging = true;
	slider->m_dragStart = slider->DisplayObject()->GlobalToLocal({ event.stageX, event.stageY });
	const float logicalPercent = slider->NormalizedValue(slider->m_value);
	slider->m_dragStartPercent = slider->m_reverse ? 1.0f - logicalPercent : logicalPercent;
	event.StopPropagation();
}

void CGSlider::OnGripPointerMove(SFairyGuiEvent& event, void* pUserData)
{
	auto* slider = static_cast<CGSlider*>(pUserData);
	if (!slider->m_dragging) return;
	const FVec2 local = slider->DisplayObject()->GlobalToLocal({ event.stageX, event.stageY });
	float percent = slider->m_dragStartPercent;
	if (slider->m_pHorizontalBar != nullptr && slider->m_barMaximumWidth > 0.0f)
		percent += (local.x - slider->m_dragStart.x) / slider->m_barMaximumWidth;
	else if (slider->m_pVerticalBar != nullptr && slider->m_barMaximumHeight > 0.0f)
		percent += (local.y - slider->m_dragStart.y) / slider->m_barMaximumHeight;
	slider->UpdateWithPercent(percent, true);
	event.StopPropagation();
}

void CGSlider::OnGripPointerUp(SFairyGuiEvent& event, void* pUserData)
{
	static_cast<CGSlider*>(pUserData)->m_dragging = false;
	event.StopPropagation();
}
}
