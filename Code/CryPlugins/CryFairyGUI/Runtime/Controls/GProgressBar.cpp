#include "GProgressBar.h"

#include "GImage.h"
#include "GLoader.h"

#include "../../Format/ByteBuffer.h"
#include "../../Format/FuiWireEnums.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Cry::FairyGUI
{
void CGProgressBar::SetSize(float width, float height)
{
	CGComponent::SetSize(width, height);
	if (m_pHorizontalBar != nullptr) m_barMaximumWidth = width - m_barWidthDelta;
	if (m_pVerticalBar != nullptr) m_barMaximumHeight = height - m_barHeightDelta;
	UpdateVisual(m_value);
}

void CGProgressBar::SetValue(double value)
{
	m_value = value;
	UpdateVisual(m_value);
}

void CGProgressBar::SetMinimum(double value)
{
	m_minimum = value;
	UpdateVisual(m_value);
}

void CGProgressBar::SetMaximum(double value)
{
	m_maximum = value;
	UpdateVisual(m_value);
}

float CGProgressBar::NormalizedValue(double value) const
{
	if (m_maximum == m_minimum) return 0.0f;
	return static_cast<float>(std::max(0.0, std::min(1.0,
		(value - m_minimum) / (m_maximum - m_minimum))));
}

void CGProgressBar::UpdateVisual(double displayValue)
{
	const float percent = NormalizedValue(displayValue);
	if (m_pTitleObject != nullptr)
	{
		char text[64] = {};
		FormatTitle(displayValue, percent, text, sizeof(text));
		m_pTitleObject->SetText(text);
	}
	if (m_pHorizontalBar != nullptr)
	{
		if (!SetBarFillAmount(m_pHorizontalBar, m_reverse ? 1.0f - percent : percent))
		{
			const float width = std::round(std::max(0.0f, m_barMaximumWidth) * percent);
			m_pHorizontalBar->SetSize(width, m_pHorizontalBar->Size().y);
			m_pHorizontalBar->SetPosition(m_reverse ? m_barStartX + m_barMaximumWidth - width : m_barStartX,
				m_pHorizontalBar->Position().y);
		}
	}
	if (m_pVerticalBar != nullptr)
	{
		if (!SetBarFillAmount(m_pVerticalBar, m_reverse ? 1.0f - percent : percent))
		{
			const float height = std::round(std::max(0.0f, m_barMaximumHeight) * percent);
			m_pVerticalBar->SetSize(m_pVerticalBar->Size().x, height);
			m_pVerticalBar->SetPosition(m_pVerticalBar->Position().x,
				m_reverse ? m_barStartY + m_barMaximumHeight - height : m_barStartY);
		}
	}
}

void CGProgressBar::FormatTitle(double displayValue, float percent, char* buffer, size_t bufferSize) const
{
	switch (m_titleType)
	{
	case 1: std::snprintf(buffer, bufferSize, "%lld/%lld",
		static_cast<long long>(std::floor(displayValue)),
		static_cast<long long>(std::floor(m_maximum))); break;
	case 2: std::snprintf(buffer, bufferSize, "%lld", static_cast<long long>(std::floor(displayValue))); break;
	case 3: std::snprintf(buffer, bufferSize, "%lld", static_cast<long long>(std::floor(m_maximum))); break;
	default: std::snprintf(buffer, bufferSize, "%d%%", static_cast<int32_t>(std::floor(percent * 100.0f))); break;
	}
}

bool CGProgressBar::SetBarFillAmount(CGObject* pBar, float amount)
{
	CImageNode* pImageNode = nullptr;
	if (auto* pImage = dynamic_cast<CGImage*>(pBar)) pImageNode = pImage->ImageNode();
	else if (auto* pLoader = dynamic_cast<CGLoader*>(pBar)) pImageNode = pLoader->ImageNode();
	if (pImageNode == nullptr || pImageNode->FillMethod() == EFillMethod::None) return false;
	pImageNode->SetFill(pImageNode->FillMethod(), pImageNode->FillOrigin(),
		pImageNode->FillClockwise(), std::max(0.0f, std::min(1.0f, amount)));
	return true;
}

Format::TResult<void> CGProgressBar::SetupComponentExtension(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	if (data.IsValid())
	{
		Format::CByteBuffer buffer(data);
		buffer.SetVersion(packageData.header.version);
		buffer.SetStringTable(&packageData.stringTable);
		auto titleType = buffer.ReadU8();
		auto reverse = buffer.ReadBool();
		if (!titleType || titleType.Value() > 3 || !reverse)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "progress bar extension is invalid"));
		m_titleType = titleType.Value();
		m_reverse = reverse.Value();
	}
	m_pTitleObject = FindChildByName("title");
	m_pHorizontalBar = FindChildByName("bar");
	m_pVerticalBar = FindChildByName("bar_v");
	if (m_pHorizontalBar != nullptr)
	{
		m_barMaximumWidth = m_pHorizontalBar->Size().x;
		m_barWidthDelta = Size().x - m_barMaximumWidth;
		m_barStartX = m_pHorizontalBar->Position().x;
	}
	if (m_pVerticalBar != nullptr)
	{
		m_barMaximumHeight = m_pVerticalBar->Size().y;
		m_barHeightDelta = Size().y - m_barMaximumHeight;
		m_barStartY = m_pVerticalBar->Position().y;
	}
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGProgressBar::SetupComponentAfterAdd(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	auto base = CGComponent::SetupComponentAfterAdd(data, packageData);
	if (!base) return base;
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 6);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) { UpdateVisual(m_value); return Format::TResult<void>::Success(); }
	auto type = buffer.ReadU8();
	if (!type) return Format::TResult<void>::Failure(type.Error());
	if (type.Value() != static_cast<uint8_t>(Format::EWireObjectType::ProgressBar))
	{
		UpdateVisual(m_value);
		return Format::TResult<void>::Success();
	}
	auto value = buffer.ReadI32();
	auto maximum = buffer.ReadI32();
	if (!value || !maximum)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "progress bar setup is truncated"));
	m_value = value.Value();
	m_maximum = maximum.Value();
	if (packageData.header.version >= 2)
	{
		auto minimum = buffer.ReadI32();
		if (!minimum) return Format::TResult<void>::Failure(minimum.Error());
		m_minimum = minimum.Value();
	}
	UpdateVisual(m_value);
	return Format::TResult<void>::Success();
}
}
