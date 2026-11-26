#pragma once

#include "../Foundation/PlatformServices.h"
#include "DragDropManager.h"
#include "../../Interface/FairyGuiEvents.h"
#include "../../Interface/FairyGuiHandles.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI
{
class CStage;
class CUIContext;
class CGComponent;
class CGObject;
struct SFairyGuiRuntimeStats;

class CInputRouter
{
public:
	CInputRouter(CUIContext& context, CStage& stage, CGComponent& root);

	void Queue(const FPointerInput& input);
	void Queue(const FKeyInput& input);
	void Queue(const FTextInput& input);
	void Queue(const FImeInput& input);
	void Update();
	bool SetPointerCapture(uint32_t pointerId, SFairyGuiObjectHandle target);
	void ReleasePointerCapture(uint32_t pointerId);
	void Reset();
	size_t QueuedInputCount() const { return m_pending.size(); }
	size_t PointerStateCount() const { return m_pointers.size(); }
	size_t PointerCaptureCount() const;
	void AccumulateRuntimeStats(SFairyGuiRuntimeStats& stats) const;
	CDragDropManager& DragDrop() { return m_dragDrop; }
	const CDragDropManager& DragDrop() const { return m_dragDrop; }

private:
	struct FPointerState
	{
		SFairyGuiObjectHandle hovered;
		SFairyGuiObjectHandle pressed;
		SFairyGuiObjectHandle captured;
		FVec2 screenPosition;
		FVec2 downScreenPosition;
	};

	CGObject* Resolve(SFairyGuiObjectHandle handle) const;
	SFairyGuiObjectHandle HitTest(const FVec2& screenPosition) const;
	void Process(const FPointerInput& input);
	void Process(const FKeyInput& input);
	void Process(const FTextInput& input);
	void Process(const FImeInput& input);
	void Dispatch(SFairyGuiObjectHandle target, EFairyGuiEventId eventId, const FPointerInput& input);
	void UpdateHover(FPointerState& state, SFairyGuiObjectHandle hit, const FPointerInput& input);
	CGObject* FindFocusable(CGObject* pObject) const;
	bool MoveFocus(EKeyCode direction);
	void CollectFocusable(CGComponent& component, std::vector<CGObject*>& output) const;
	bool IsNavigationCandidate(const CGObject& object) const;
	void ActivateFocusedObject(CGObject& object) const;
	static bool CapturePointerFromEvent(void* pContext, uint32_t pointerId,
		SFairyGuiObjectHandle target);
	static void ReleasePointerFromEvent(void* pContext, uint32_t pointerId);

	struct FQueuedInput
	{
		enum class EType : uint8_t { Pointer, Key, Text, Ime } type = EType::Pointer;
		FPointerInput pointer;
		FKeyInput key;
		FTextInput text;
		FImeInput ime;
	};

	CUIContext& m_context;
	CStage& m_stage;
	CGComponent& m_root;
	CDragDropManager m_dragDrop;
	std::vector<FQueuedInput> m_pending;
	std::unordered_map<uint32_t, FPointerState> m_pointers;
};
}
