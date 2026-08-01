#pragma once

#include "InputTypes.h"
#include "../../Interface/FairyGuiEvents.h"
#include "../../Interface/FairyGuiHandles.h"

#include <cstdint>

namespace Cry::FairyGUI
{
class CUIContext;
class CGComponent;
class CGObject;

// Owns only weak generation handles. The visual agent remains owned by GRoot.
class CDragDropManager
{
public:
	CDragDropManager(CUIContext& context, CGComponent& root);

	bool StartDrag(SFairyGuiObjectHandle source, SFairyGuiObjectHandle visualAgent,
		uint32_t pointerId, const FVec2& screenPosition, const FVec2& grabOffset = {});
	void Cancel();
	void Cancel(uint32_t pointerId);
	bool IsDragging() const { return m_source.IsValid(); }
	bool IsDragging(uint32_t pointerId) const { return IsDragging() && m_pointerId == pointerId; }
	SFairyGuiObjectHandle Source() const { return m_source; }

	void OnPointerMove(const FPointerInput& input);
	void OnPointerUp(SFairyGuiObjectHandle dropTarget, const FPointerInput& input);

private:
	CGObject* Resolve(SFairyGuiObjectHandle handle) const;
	void Dispatch(SFairyGuiObjectHandle target, EFairyGuiEventId eventId,
		SFairyGuiObjectHandle dragSource, const FPointerInput& input);
	void RestoreAgent();

	CUIContext& m_context;
	CGComponent& m_root;
	SFairyGuiObjectHandle m_source;
	SFairyGuiObjectHandle m_agent;
	FVec2 m_grabOffset;
	uint32_t m_pointerId = 0;
	bool m_agentWasTouchable = false;
	bool m_agentWasVisible = false;
};
}
