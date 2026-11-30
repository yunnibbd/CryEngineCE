#pragma once

#include "CanvasAsset.h"

#include <CrySystem/TimeValue.h>
#include <array>
#include <deque>
#include <vector>
#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace Cry::GameUI
{
struct SCanvas;

struct SCanvasBatch
{
	std::vector<SUIVertex> vertices;
	std::vector<uint32> indices;
	std::vector<SUIDrawCommand> commands;
	std::vector<SUICommandConstants> constants;
	uint32 visibleElements = 0;
	uint32 visibleListRows = 0;
};

struct SCanvasBatchKey
{
	string locale;
	uint64 revision = 0;
	uint32 layout = 0;
	uint32 device = 0;
	uint32 width = 0;
	uint32 height = 0;
	float textScale = 1.0f;
	int focus = -1;
	int hover = -1;
	int pressed = -1;
	int dropdown = -1;
	bool highContrast = false;
	bool textReady = false;
	uint32 fontGeneration = 0;

	bool operator==(const SCanvasBatchKey& other) const;
};

struct SListItemState
{
	uint64 key = 0;
	string text;
	uint64 parentKey = 0;
	std::vector<std::pair<string, SBindingValue>> fields;
	std::vector<size_t> children;
	unsigned int depth = 0;
};

struct SListHit
{
	uint64 key = 0;
	int control = -1;
	bool expander = false;
	int  tableColumn = -1;

	bool operator==(const SListHit& other) const
	{
		return key == other.key && control == other.control && expander == other.expander && tableColumn == other.tableColumn;
	}
};

struct STextEditState
{
	string text;
	size_t caret = 0;
	size_t selection = 0;
};

struct STextCaret
{
	size_t offset = 0;
	Vec2 position = Vec2(ZERO);
};

struct SVisualTransform
{
	Vec2 x = Vec2(1, 0);
	Vec2 y = Vec2(0, 1);
	Vec2 translation = Vec2(ZERO);
	bool active = false;

	Vec2 Vector(const Vec2& value) const { return x * value.x + y * value.y; }
	Vec2 Map(const Vec2& value) const { return Vector(value) + translation; }
	Vec2 Unmap(const Vec2& value) const;
	SRect Bounds(const SRect& rect) const;
};

struct SElementState
{
	string              text;
	string              imageSource;
	string              composition;
	std::vector<std::pair<string, string>> textParameters;
	std::vector<SListItemState> items;
	std::unordered_map<uint64, size_t> itemIndices;
	std::unordered_set<uint64> collapsedItems;
	std::vector<size_t> visibleItems;
	std::vector<float>  listRowOffsets;
	std::unordered_set<uint64> selectedRows;
	string              listFilter;
	int                 listSortColumn = -1;
	bool                listSortDescending = false;
	SListHit            listHover;
	SListHit            listPress;
	int                 listFocusControl = -1;
	int                 listFocusColumn = -1;
	std::unique_ptr<SCanvas> row;
	std::vector<std::unique_ptr<SCanvas>> cells;
	SCanvas* ListTemplate(int column) const
	{
		if (column < 0)
			return row.get();
		return static_cast<size_t>(column) < cells.size() ? cells[column].get() : nullptr;
	}
	uint64              selectedRow = 0;
	uint64              selectionAnchor = 0;
	float               value = 1.0f;
	float               upperValue = 1.0f;
	bool                adjustUpper = false;
	bool                capturingKey = false;
	float               scroll = 0.0f;
	float               visibleTime = 0.0f;
	float               visibilityOpacity = 0.0f;
	bool                checked = false;
	SNodeVisibility     visibility;
	ENodeVisibility     visibilityOverride = ENodeVisibility::Inherit;
	ENodeVisibility     previewVisibility = ENodeVisibility::Inherit;
	bool                hitTestChildren = true;
	Vec2                preferred = Vec2(ZERO);
	Vec2                measuredContent = Vec2(ZERO);
	SRect               bounds;
	SRect               clip;
	SRect               visualBounds;
	SRect               visualClip;
	SRect               childClip;
	Vec2                transformOrigin = Vec2(ZERO);
	Vec2                layoutOffset = Vec2(ZERO);
	float               layoutScale = 1.0f;
	float               transformScale = 1.0f;
	SVisualTransform    geometryTransform;
	float               opacity = 1.0f;
	SElementPresentation presentation;
	double              animationTime = -1.0;
	string              activeAnimation;
	float               activeAnimationDuration = 0.0f;
	int                 animationDirection = 0;
	int                 interactionAnimation = -1;
	bool                animationFromInteraction = false;
	uint32              animationColor = 0;
	bool                hasAnimationColor = false;
	uint32              stateColor = 0;
	uint32              stateColorFrom = 0;
	uint32              stateColorTarget = 0;
	uint32              stateTextColor = 0;
	uint32              stateTextColorFrom = 0;
	uint32              stateTextColorTarget = 0;
	float               stateElapsed = 0.0f;
	bool                wasVisible = false;
	bool                draggingValue = false;
	uint64              retainedLayerId = 0;
	uint32              layerRefreshRequest = 0;
	float               scrollLimit = 0.0f;
	int                 selected = 0;
	size_t              caret = 0;
	size_t              selection = 0;
	float               textOffset = 0.0f;
	std::vector<std::pair<size_t, float>> caretPositions;
	std::vector<STextCaret> multilineCarets;
	std::deque<STextEditState> undoText;
	std::deque<STextEditState> redoText;
	SRect               inputCaret;
	float               dragStart = 0.0f;
	float               dragValue = 0.0f;

	size_t ListCount(const SElement& element) const;
	SListItemState& ListItem(const SElement& element, size_t position);
	const SListItemState& ListItem(const SElement& element, size_t position) const;
	float ListScrollLimit(const SElement& element) const;
	float ListRowStart(const SElement& element, size_t row) const;
	float ListRowHeight(const SElement& element, size_t row) const;
	size_t ListRowAt(const SElement& element, float y) const;
};

struct SCanvas
{
	explicit SCanvas(std::shared_ptr<const SCanvasDefinition> asset);

	void SetClientSize(const Vec2& size);
	bool SetSafeArea(const Vec4* insets);
	void UpdateLayout();
	void SetMeasuredContent(int index, const Vec2& size);
	void UpdateVisuals(float dt);
	bool HandlePointer(EPointerEvent event, const Vec2& position, const SElement*& activated, bool extendSelection = false);
	bool HandleKey(EKey key, bool extendSelection = false);
	bool HandleText(const char* utf8, bool composing);
	bool HasTextFocus() const;
	bool IsSearchingDropdown() const;
	bool SampleAnimationTrack(const char* element, const char* clip, const char* input, ETrackProperty property, float time, Vec4& value) const;
	bool CopySelection(string& selected) const;
	bool HandleScroll(const Vec2& position, float rows);
	bool SetListEntries(int index, const SListEntry* entries, size_t count);
	bool UpdateListEntry(int index, const SListEntry& entry);
	bool SetTreeItemExpanded(int index, uint64 key, bool expanded);
	bool SetListFilter(int index, const char* filter);
	bool PopListAction(SListAction& action, string* columnField = nullptr);
	void SetGroupVisible(const char* group, bool visible);
	bool SetNodeVisibility(int index, ENodeVisibility visibility, bool preview);
	bool SetPreviewVisibility(const SNodePreviewVisibility* overrides, size_t count);
	struct SVisualInteraction
	{
		bool hovered;
		bool focused;
		bool pressed;
		bool checked;
		bool disabled;
		uint32 Color(const SElement& element) const;
		uint32 TextColor(const SElement& element) const;
	};
	bool SetControlStatePreview(int index, EPreviewControlState state);
	SVisualInteraction VisualInteraction(int index) const;
	enum class EFocusIndicator { None, TopStroke, Outline };
	EFocusIndicator GetFocusIndicator(const SElement& element, int focusOwner) const;
	void SetInputGroup(const char* group);
	bool PushInputGroup(const char* group);
	bool PopInputGroup();
	bool HasInputGroup() const { return !m_inputGroup.empty(); }
	bool ConsumeAction(const char* action);
	string PopAction();
	void QueueAction(const char* action);
	bool SetBinding(const char* name, const SBindingValue& value);
	bool GetBinding(const char* name, SBindingValue& value) const;
	void SetControlValue(int index, float value);
	bool SetRange(int index, float lower, float upper);
	bool IsCapturingKey() const;
	bool CaptureNamedKey(const char* name);
	void SetChecked(int index, bool checked);
	bool PlayAnimation(const char* element, bool reverse);
	bool PlayNamedAnimation(const char* name, bool reverse);
	bool PreviewNamedAnimation(const char* name);
	void SetPlayback(ECanvasPlaybackState state, float time = -1.0f);
	void ResetInitialFocus(const SCanvas* previous);
	SCanvasPlaybackInfo Playback() const;
	string ResolveTooltip(const string& locale) const;
	int InspectElement(const Vec2& pointer, bool hitTest = false);
	int InspectHitTarget(const Vec2& pointer);
	bool IsDropdownOpen(int index) const { return m_dropdown == index; }
	int OpenDropdown() const { return m_dropdown; }
	void InvalidatePaint() { ++paintRevision; }
	struct SChoicePopup
	{
		SRect firstRow;
		int rows = 0;
		int first = 0;

		SRect RowBounds(int row) const { return { firstRow.position + Vec2(0, row * firstRow.size.y), firstRow.size }; }
	};
	SChoicePopup GetChoicePopup() const;
	int DropdownChoice(const SChoicePopup& popup, int row) const;
	bool IsChoiceFocused(int choice) const { return choice >= 0 && choice == m_filteredChoices[m_choiceCursor]; }
	string DropdownFilter() const { return m_dropdownFilter + m_dropdownComposition; }
	bool GetAnchorGeometry(int index, SElementAnchorGeometry& geometry) const;
	bool IsVisible(int index) const;
	bool ParticipatesInLayout(int index) const;
	bool CanFocus(int index) const;
	bool IsInteractionEnabled(int index) const;
	string EffectiveGroup(int index) const;
	int  FindElement(const char* id) const;
	void Trace(const char* event, int target, const char* detail = "", const Vec2& pointer = Vec2(ZERO));
	const char* NodeId(int index) const;

	const std::shared_ptr<const SCanvasDefinition> asset;
	const SCanvasDefinition& definition;
	std::vector<SElementState> states;
	SCanvasStats            stats;
	uint32                  layoutPasses = 0;
	uint32                  visibilityRevision = 0;
	Vec2                    clientSize = Vec2(ZERO);
	Vec2                    origin = Vec2(ZERO);
	float                   scale = 0.0f;
	float                   pageOpacity = 1.0f;
	Vec2                    pageOffset = Vec2(ZERO);
	SPageScrim              pageScrim;
	int                     hover = -1;
	int                     pressed = -1;
	int                     focus = -1;
	int                     previousFocus = -1;
	SBatchBreakdown         batchBreakdown;
	CTimeValue              lastDrawTime;
	std::array<float, 240>  cpuTimings{};
	uint32                  cpuFrames = 0;
	string                  locale;
	float                   textScale = 1.0f;
	bool                    highContrast = false;
	bool                    reduceMotion = false;
	bool                    layoutOverlay = false;
	int                     inspected = -1;
	SCanvasGuides           guides;
	struct STraceLog
	{
		std::deque<SCanvasTraceEvent> events;
		int lastPointerTarget = -1;
		bool enabled = false;
	};
	std::unique_ptr<STraceLog> trace;
	bool                    retainBatches = true;
	uint64                  paintRevision = 0;
	std::unique_ptr<SCanvasBatch> drawBatch;
	SCanvasBatchKey          drawBatchKey;
	TCanvasActionHandler    actionHandler = nullptr;
	void*                   actionContext = nullptr;

private:
	Vec4 EffectiveSafeArea(const Vec2& size) const;
	std::optional<Vec4> m_safeArea;
	int m_previewControl = -1;
	EPreviewControlState m_controlPreview = EPreviewControlState::Live;
	bool m_pointerFocus = false;
	void SetPointerFocus(bool pointer);
	bool HandleControlKey(EKey key, bool extendSelection);
	void Arrange(int parent, const SLayout& layout, const SRect& bounds, const SRect& clip);
	void UpdateGroupBounds();
	Vec2 Measure(int index) const;
	bool IsGroupVisible(const SElement& element) const;
	void ResolveNodeVisibility(int index);
	bool CanOpenContextMenu(int index) const;
	int HitTest(const Vec2& position, bool list) const;
	bool CanScroll(int index) const;
	bool MasksContain(int index, const Vec2& position) const;
	const SElement* Activate(int index);
	void Focus(int index);
	void SwitchInputGroup(const string& group, int focusIndex);
	void SelectChoice(int index, int choice);
	void SetChoiceIndex(int index, int choice);
	bool StepChoice(int index, int direction);
	void RefreshVisibility();
	void SetScroll(int index, float scroll);
	SListHit HitListItem(int index, const Vec2& position);
	const SElement* ActivateListItem(int index, const SListHit& hit, bool extendSelection = false);
	bool NavigateList(int index, EKey key, bool extendSelection);
	void QueueListAction(const SElement& element, const char* action, uint64 key, uint64 targetKey, const SBindingValue& value, int column = -1);
	int HitChoice(const Vec2& position) const;
	void FocusChoice(int cursor);
	void OpenChoices(int index);
	void FilterChoices();
	bool HandleDropdownKey(EKey key);
	bool InputGroupContains(int index) const;
	void SetCaretFromPoint(int index, const Vec2& pointer, bool extendSelection);
	bool EditText(EKey key, bool extendSelection);
	void CommitNumber(int index);
	bool EditMultilinePosition(SElementState& state, EKey key);
	int FindBinding(const char* name) const;
	Vec2 ToLayoutPosition(const Vec2& position) const;
	float NamedAnimationDuration(const char* name) const;
	void UpdateAnimationCues(float deltaTime);
	float PreviewAnimationDuration() const;
	bool PreviewAnimationLoops() const;

	std::vector<string> m_hiddenGroups;
	std::vector<float> m_animationInputs;
	string m_inputGroup;
	std::deque<string> m_actions;
	struct SQueuedListAction
	{
		SListAction action;
		string column;
	};
	std::deque<SQueuedListAction> m_listActions;
	int m_dragList = -1;
	uint64 m_dragKey = 0;
	Vec2 m_listPressPoint = Vec2(ZERO);
	bool m_extendListSelection = false;
	int m_savedFocus = -1;
	std::vector<std::pair<string, int>> m_modalStack;
	int m_dropdown = -1;
	Vec2 m_contextPoint = Vec2(ZERO);
	string m_dropdownFilter;
	string m_dropdownComposition;
	std::vector<int> m_filteredChoices;
	int m_choiceCursor = 0;
	int m_choiceScroll = 0;
	bool m_layoutDirty = true;
	std::vector<int> m_scrolledContainers;
	SRect m_rootClip;
	ECanvasPlaybackState m_playback = ECanvasPlaybackState::Live;
	double m_playhead = 0.0;
	string m_previewAnimation;
	float m_namedPreviewDuration = 0.0f;
	struct SCuePlayback
	{
		string animation;
		float duration;
		float time;
		bool reverse;
		bool initial = true;
	};
	std::vector<SCuePlayback> m_cuePlayback;
};

string CurrentLocale(const SCanvas& canvas);
float AnimationPosition(EAnimationPlayback playback, float duration, double seconds, bool repeat);
uint32 InterpolateColor(uint32 start, uint32 end, float alpha);
float ChoiceGutter(float width, float fontSize);
size_t ListColumns(const SElement& element);
float ListItemIndent(const SListItemState& item, float width);
float TableColumnsWeight(const SElement& element);
string ListCellText(const SListItemState& item, const string& name);
Vec2 ValueSliderTrack(float width, float gutter);
string ResolveText(const string& locale, const SElement& element, const SElementState& state, bool checked);
inline string ResolveText(const string& locale, const SElement& element, const SElementState& state)
{
	return ResolveText(locale, element, state, state.checked);
}
string ResolveLabel(const string& value, const string& locale);
string ResolveChoiceLabel(const SChoice& choice, const string& locale);
}
