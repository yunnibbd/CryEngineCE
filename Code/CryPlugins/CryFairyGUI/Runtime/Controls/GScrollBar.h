#pragma once

#include "GComponent.h"

namespace Cry::FairyGUI
{
class CScrollPane;

class CGScrollBar final : public CGComponent
{
public:
	explicit CGScrollBar(CUIContext& context) : CGComponent(context, EObjectType::ScrollBar) {}
	void SetScrollPane(CScrollPane* pTarget, bool vertical);
	void SetDisplayPercent(float percent);
	void SetScrollPercent(float percent);
	float MinimumSize() const;
	Format::TResult<void> SetupComponentExtension(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;

private:
	static void OnBarPointerDown(SFairyGuiEvent& event, void* pUserData);
	static void OnGripPointerDown(SFairyGuiEvent& event, void* pUserData);
	static void OnGripPointerMove(SFairyGuiEvent& event, void* pUserData);
	static void OnGripPointerUp(SFairyGuiEvent& event, void* pUserData);
	static void OnArrowOne(SFairyGuiEvent& event, void* pUserData);
	static void OnArrowTwo(SFairyGuiEvent& event, void* pUserData);

	CScrollPane* m_pTarget = nullptr;
	CGObject* m_pGrip = nullptr;
	CGObject* m_pBar = nullptr;
	CGObject* m_pArrowOne = nullptr;
	CGObject* m_pArrowTwo = nullptr;
	FVec2 m_dragOffset;
	bool m_fixedGripSize = false;
	bool m_vertical = false;
	bool m_dragging = false;
	bool m_listenersInstalled = false;
};
}
