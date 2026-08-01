#pragma once

#include "GComponent.h"

#include <cstddef>

namespace Cry::FairyGUI
{
class CGProgressBar : public CGComponent
{
public:
	explicit CGProgressBar(CUIContext& context, EObjectType type = EObjectType::ProgressBar)
		: CGComponent(context, type) {}

	void SetSize(float width, float height) override;
	void SetValue(double value);
	bool SetNumericValue(double value) override { SetValue(value); return true; }
	double GetNumericValue() const override { return Value(); }
	void SetMinimum(double value);
	void SetMaximum(double value);
	double Value() const { return m_value; }
	double Minimum() const { return m_minimum; }
	double Maximum() const { return m_maximum; }
	Format::TResult<void> SetupComponentExtension(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	Format::TResult<void> SetupComponentAfterAdd(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;

protected:
	void UpdateVisual(double displayValue);
	virtual void FormatTitle(double displayValue, float percent, char* buffer, size_t bufferSize) const;
	float NormalizedValue(double value) const;
	bool SetBarFillAmount(CGObject* pBar, float amount);

	CGObject* m_pTitleObject = nullptr;
	CGObject* m_pHorizontalBar = nullptr;
	CGObject* m_pVerticalBar = nullptr;
	double m_minimum = 0.0;
	double m_maximum = 100.0;
	double m_value = 0.0;
	float m_barMaximumWidth = 0.0f;
	float m_barMaximumHeight = 0.0f;
	float m_barWidthDelta = 0.0f;
	float m_barHeightDelta = 0.0f;
	float m_barStartX = 0.0f;
	float m_barStartY = 0.0f;
	uint8_t m_titleType = 0;
	bool m_reverse = false;
};
}
