#pragma once

#include "GProgressBar.h"

namespace Cry::FairyGUI
{
class CGSlider final : public CGProgressBar
{
public:
	explicit CGSlider(CUIContext& context) : CGProgressBar(context, EObjectType::Slider)
	{
		SetFocusable(true);
	}

	void SetSize(float width, float height) override;
	void SetValue(double value);
	Format::TResult<void> SetupComponentExtension(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	Format::TResult<void> SetupComponentAfterAdd(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;

private:
	static void OnPointerDown(SFairyGuiEvent& event, void* pUserData);
	static void OnGripPointerDown(SFairyGuiEvent& event, void* pUserData);
	static void OnGripPointerMove(SFairyGuiEvent& event, void* pUserData);
	static void OnGripPointerUp(SFairyGuiEvent& event, void* pUserData);
	void UpdateWithPercent(float percent, bool manual);
	void UpdateSliderVisual();
	void FormatTitle(double displayValue, float percent, char* buffer, size_t bufferSize) const override;

	CGObject* m_pGripObject = nullptr;
	FVec2 m_dragStart;
	float m_dragStartPercent = 0.0f;
	bool m_wholeNumbers = false;
	bool m_changeOnClick = false;
	bool m_dragging = false;
	bool m_listenersInstalled = false;
};
}
