#pragma once

#include "CanvasAsset.h"

#include <CrySystem/TimeValue.h>
#include <array>
#include <vector>
#include <memory>

namespace Cry::GameUI
{
struct SCanvas;

struct SElementState
{
	string              text;
	string              composition;
	std::vector<std::pair<uint64, string>> items;
	std::unique_ptr<SCanvas> row;
	uint64              selectedRow = 0;
	float               value = 1.0f;
	float               scroll = 0.0f;
	float               visibleTime = 0.0f;
	bool                checked = false;
	bool                visible = false;
	Vec2                preferred = Vec2(ZERO);
	SRect               bounds;
	SRect               clip;
	SRect               visualBounds;
	SRect               visualClip;
	SRect               childClip;
	Vec2                transformOrigin = Vec2(ZERO);
	float               transformScale = 1.0f;
	float               opacity = 1.0f;
	float               animationTime = -1.0f;
	int                 animationDirection = 0;
	uint32              animationColor = 0;
	bool                hasAnimationColor = false;
	bool                wasVisible = false;
	float               scrollLimit = 0.0f;
	int                 selected = 0;
	size_t              caret = 0;
	size_t              selection = 0;
	float               textOffset = 0.0f;
	std::vector<std::pair<size_t, float>> caretPositions;
};

struct SCanvas
{
	explicit SCanvas(std::shared_ptr<const SCanvasDefinition> asset);

	void SetClientSize(const Vec2& size);
	void UpdateLayout();
	void UpdateVisuals(float dt);
	bool HandlePointer(EPointerEvent event, const Vec2& position, const SElement*& activated);
	bool HandleKey(EKey key, bool extendSelection = false);
	bool HandleText(const char* utf8, bool composing);
	bool HasTextFocus() const;
	bool CopySelection(string& selected) const;
	bool HandleScroll(const Vec2& position, float rows);
	void SetGroupVisible(const char* group, bool visible);
	void SetInputGroup(const char* group);
	bool PushInputGroup(const char* group);
	bool PopInputGroup();
	bool HasInputGroup() const { return !m_inputGroup.empty(); }
	bool ConsumeAction(const char* action);
	bool SetBinding(const char* name, const SBindingValue& value);
	bool GetBinding(const char* name, SBindingValue& value) const;
	void SetControlValue(int index, float value);
	bool PlayAnimation(const char* element, bool reverse);
	int InspectElement(const Vec2& pointer);
	bool IsDropdownOpen(int index) const { return m_dropdown == index; }
	SRect ChoiceBounds(int index, int choice) const;
	bool IsVisible(int index) const;
	string EffectiveGroup(int index) const;
	int  FindElement(const char* id) const;

	const std::shared_ptr<const SCanvasDefinition> asset;
	const SCanvasDefinition& definition;
	std::vector<SElementState> states;
	SCanvasStats            stats;
	uint32                  layoutPasses = 0;
	Vec2                    clientSize = Vec2(ZERO);
	Vec2                    origin = Vec2(ZERO);
	float                   scale = 0.0f;
	int                     hover = -1;
	int                     pressed = -1;
	int                     focus = -1;
	CTimeValue              lastDrawTime;
	std::array<float, 240>  cpuTimings{};
	uint32                  cpuFrames = 0;
	string                  locale;
	bool                    layoutOverlay = false;
	int                     inspected = -1;

private:
	void Arrange(int parent, const SLayout& layout, const SRect& bounds, const SRect& clip);
	Vec2 Measure(int index) const;
	bool IsGroupVisible(const SElement& element) const;
	static bool IsFocusable(const SElement& element);
	bool CanFocus(int index) const;
	int HitTest(const Vec2& position, bool list) const;
	const SElement* Activate(int index);
	void Focus(int index);
	void SwitchInputGroup(const string& group, int focusIndex);
	void SelectChoice(int index, int choice);
	int HitChoice(const Vec2& position) const;
	bool InputGroupContains(int index) const;
	void SetCaretFromPoint(int index, const Vec2& pointer, bool extendSelection);
	bool EditText(EKey key, bool extendSelection);
	int FindBinding(const char* name) const;
	Vec2 ToLayoutPosition(const Vec2& position) const;

	std::vector<string> m_hiddenGroups;
	string m_inputGroup;
	std::vector<string> m_actions;
	int m_savedFocus = -1;
	std::vector<std::pair<string, int>> m_modalStack;
	int m_dropdown = -1;
	bool m_layoutDirty = true;
	SRect m_rootClip;
};
}
