#include "StdAfx.h"
#include "Canvas.h"
#include "Text/UnicodeGraphemes.h"

#include <CrySystem/IConsole.h>
#include <CrySystem/ILocalizationManager.h>
#include <CrySystem/ITimer.h>
#include <CrySystem/XML/IXml.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>

namespace Cry::GameUI
{
namespace
{
std::string CaseFoldAscii(const string& text)
{
	std::string result(text.c_str(), text.size());
	for (char& c : result)
		if (c >= 'A' && c <= 'Z')
			c = static_cast<char>(c + ('a' - 'A'));
	return result;
}

void SaveTextState(SElementState& state, std::deque<STextEditState>& history)
{
	if (history.size() == 32)
		history.pop_front();
	history.push_back({ state.text, state.caret, state.selection });
}

void ClearTextGeometry(SElementState& state)
{
	state.caretPositions.clear();
	state.multilineCarets.clear();
	state.inputCaret = {};
}

float SnapSliderValue(float value, float step)
{
	value = clamp_tpl(value, 0.0f, 1.0f);
	return step > 0.0f && value < 1.0f ? clamp_tpl(std::round(value / step) * step, 0.0f, 1.0f) : value;
}
}

float ChoiceGutter(float width, float fontSize) { return std::min(width * 0.22f, fontSize * 2.0f); }

Vec2 ValueSliderTrack(float width, float gutter)
{
	return Vec2(std::min(width * 0.56f, gutter * 3.14f), width - gutter);
}

bool SCanvasBatchKey::operator==(const SCanvasBatchKey& other) const
{
	return revision == other.revision && layout == other.layout && device == other.device
	    && width == other.width && height == other.height && textScale == other.textScale
	    && focus == other.focus && hover == other.hover && pressed == other.pressed && dropdown == other.dropdown
	    && highContrast == other.highContrast && textReady == other.textReady && locale == other.locale
	    && fontGeneration == other.fontGeneration;
}

SCanvas::SCanvas(std::shared_ptr<const SCanvasDefinition> compiled)
	: asset(std::move(compiled))
	, definition(*asset)
	, states(definition.elements.size())
	, m_animationInputs(definition.animationInputs.size(), 0.0f)
{
	pageScrim = definition.pageScrim;
	focus = FindElement(definition.initialFocus.c_str());
	for (size_t i = 0; i < states.size(); ++i)
	{
		const SElement& element = definition.elements[i];
		retainBatches &= element.tracks.empty() && element.fadeIn <= 0 && element.type != EElementType::Image
		    && element.stateDuration <= 0.0f
		    && element.type != EElementType::TextField && element.type != EElementType::List && element.type != EElementType::Scrollbar;
		states[i].text = element.text;
		states[i].value = element.range ? SnapSliderValue(element.value, element.step) : element.value;
		states[i].upperValue = element.range ? SnapSliderValue(element.upperValue, element.step) : element.upperValue;
		if (element.numeric)
			states[i].text.Format("%.7g", element.value);
		states[i].checked = element.startsChecked;
		if (element.rowTemplate)
			states[i].row = std::make_unique<SCanvas>(element.rowTemplate);
		for (size_t column = 0; column < element.tableColumns.size(); ++column)
			if (const auto& cell = element.tableColumns[column].cellTemplate)
			{
				auto& cells = states[i].cells;
				if (cells.empty())
					cells.resize(element.tableColumns.size());
				cells[column] = std::make_unique<SCanvas>(cell);
			}
		states[i].caret = states[i].selection = states[i].text.size();
		if (!element.choices.empty())
		{
			const auto choice = std::find_if(element.choices.begin(), element.choices.end(),
				[&element](const auto& value) { return value.id == element.text; });
			states[i].selected = choice == element.choices.end() ? 0 : static_cast<int>(choice - element.choices.begin());
		}
		if (element.startsHidden && !element.group.empty() && IsGroupVisible(element))
			m_hiddenGroups.push_back(element.group);
	}
	for (size_t i = 0; i < states.size(); ++i)
		if (states[i].checked && !definition.elements[i].radioGroup.empty())
			SetChecked(static_cast<int>(i), true);
}

bool SCanvas::HandlePointer(EPointerEvent event, const Vec2& position, const SElement*& activated, bool extendSelection)
{
	activated = nullptr;
	if (event == EPointerEvent::Press || event == EPointerEvent::Context)
		SetPointerFocus(true);
	UpdateLayout();
	if (event == EPointerEvent::Context)
	{
		for (int hit = InspectElement(position, true); hit >= 0; hit = definition.elements[hit].parent)
		{
			const SElement& element = definition.elements[hit];
			if (element.contextMenu.empty() || !states[hit].visibility.hitTestable
			    || !InputGroupContains(hit) || !IsInteractionEnabled(hit))
				continue;
			const int menu = FindElement(element.contextMenu.c_str());
			if (CanOpenContextMenu(menu))
			{
				m_contextPoint = ToLayoutPosition(position);
				OpenChoices(menu);
				return true;
			}
		}
		return false;
	}
	if (event == EPointerEvent::Cancel || event == EPointerEvent::Leave)
	{
		hover = -1;
		if (event == EPointerEvent::Cancel)
		{
			pressed = -1;
			m_dropdown = -1;
			m_dragList = -1;
			if (focus >= 0)
			{
				states[focus].composition.clear();
				states[focus].capturingKey = false;
			}
		}
		return false;
	}
	if (m_dropdown >= 0 && event == EPointerEvent::Move)
	{
		const int choice = HitChoice(position);
		if (choice >= 0 && choice != m_filteredChoices[m_choiceCursor])
		{
			m_choiceCursor = static_cast<int>(std::find(m_filteredChoices.begin(), m_filteredChoices.end(), choice) - m_filteredChoices.begin());
			InvalidatePaint();
		}
		return true;
	}
	if (m_dropdown >= 0 && event == EPointerEvent::Press)
	{
		const int choice = HitChoice(position);
		const int dropdown = m_dropdown;
		if (choice == -2)
			return true;
		m_dropdown = -1;
		if (choice >= 0)
		{
			SelectChoice(dropdown, choice);
			activated = &definition.elements[dropdown];
			return true;
		}
		return true;
	}
	hover = HitTest(position, false);
	const bool listUnderPointer = hover >= 0 && definition.elements[hover].type == EElementType::List
	                           && !definition.elements[hover].choiceStepper;
	if (listUnderPointer)
		states[hover].listHover = HitListItem(hover, position);
	if (event == EPointerEvent::Press)
	{
		pressed = hover;
		m_dragList = -1;
		if (listUnderPointer)
		{
			states[hover].listPress = states[hover].listHover;
			m_extendListSelection = extendSelection && definition.elements[hover].multiSelect;
			m_listPressPoint = ToLayoutPosition(position);
		}
		Focus(hover);
		if (HasTextFocus())
			SetCaretFromPoint(focus, position, false);
	}
	else if ((event == EPointerEvent::Move || event == EPointerEvent::Release)
	         && pressed == focus && HasTextFocus())
		SetCaretFromPoint(focus, position, true);
	const int captured = pressed;
	if (captured >= 0)
	{
		const SElement& element = definition.elements[captured];
		const EElementType type = element.type;
		SElementState& state = states[captured];
		const SRect& bounds = state.visualBounds;
		const Vec2 local = state.geometryTransform.Unmap(ToLayoutPosition(position)) - bounds.position;
		if (element.numeric && bounds.size.x > 0.0f)
		{
			const float gutter = ChoiceGutter(bounds.size.x, element.fontSize * state.transformScale);
			if (event == EPointerEvent::Press)
			{
				state.draggingValue = local.x >= bounds.size.x - gutter;
				state.dragStart = local.x;
				state.dragValue = state.value;
			}
			else if (state.draggingValue)
			{
				const float step = element.step > 0.0f ? element.step : 1.0f;
				const float delta = (local.x - state.dragStart) / (6.0f * state.transformScale);
				if (event == EPointerEvent::Move)
					SetControlValue(captured, state.dragValue + std::round(delta) * step);
				else if (event == EPointerEvent::Release)
				{
					if (hover == captured && std::abs(delta) < 0.5f)
						SetControlValue(captured, state.dragValue + (local.y < bounds.size.y * 0.5f ? step : -step));
					if (state.dragValue != state.value)
						QueueAction(element.action.c_str());
					state.draggingValue = false;
				}
			}
		}
		if (event == EPointerEvent::Move && type == EElementType::List && !m_extendListSelection && !element.dropAction.empty()
		    && state.listPress.key && state.listPress.control < 0 && !state.listPress.expander
		    && (ToLayoutPosition(position) - m_listPressPoint).GetLengthSquared() >= 25.0f)
		{
			m_dragList = captured;
			m_dragKey = state.listPress.key;
		}
		if (type == EElementType::Slider && bounds.size.x > 0)
		{
			if (element.range)
			{
				const float value = local.x / bounds.size.x;
				if (event == EPointerEvent::Press)
					state.adjustUpper = std::abs(value - state.upperValue) < std::abs(value - state.value);
				if (state.adjustUpper)
					SetRange(captured, state.value, std::max(state.value, value));
				else
					SetControlValue(captured, std::min(state.upperValue, value));
			}
			else if (element.valueScale <= 0.0f)
				SetControlValue(captured, local.x / bounds.size.x);
			else
			{
				const float gutter = ChoiceGutter(bounds.size.x, element.fontSize * state.transformScale);
				const Vec2 track = ValueSliderTrack(bounds.size.x, gutter);
				if (event == EPointerEvent::Press)
					state.draggingValue = local.x >= track.x && local.x <= track.y;
				if (state.draggingValue)
					SetControlValue(captured, (local.x - track.x) / (track.y - track.x));
				else if (event == EPointerEvent::Release && hover == captured && local.x >= 0.0f && local.x <= bounds.size.x)
				{
					const int direction = local.x <= gutter ? -1 : local.x >= track.y ? 1 : 0;
					if (direction)
						SetControlValue(captured, state.value + direction * (element.step > 0.0f ? element.step : 0.05f));
				}
			}
		}
		if (type == EElementType::Scrollbar && bounds.size.y > 0)
			SetControlValue(captured, local.y / bounds.size.y);
		if (event == EPointerEvent::Release && hover == captured && bounds.size.x > 0.0f)
		{
			if (type == EElementType::Tabs)
				SelectChoice(captured, static_cast<int>(local.x / bounds.size.x * element.choices.size()));
			if (element.choiceStepper && local.x >= 0.0f && local.x <= bounds.size.x)
			{
				const float gutter = ChoiceGutter(bounds.size.x, element.fontSize * state.transformScale);
				const int direction = local.x <= gutter ? -1 : local.x >= bounds.size.x - gutter ? 1 : 0;
				if (direction || type == EElementType::ToggleButton)
					StepChoice(captured, direction);
			}
		}
	}
	if (event == EPointerEvent::Release)
	{
		const int previousPress = pressed;
		pressed = -1;
		if (m_dragList >= 0)
		{
			const int source = m_dragList;
			m_dragList = -1;
			if (source == hover && states[source].itemIndices.count(m_dragKey) && states[source].listHover.key != m_dragKey)
			{
				const SElement& element = definition.elements[source];
				QueueListAction(element, element.dropAction.c_str(), m_dragKey, states[source].listHover.key, {});
				activated = &element;
			}
		}
		else if (previousPress == hover && listUnderPointer)
		{
			const auto& state = states[hover];
			if (state.listPress == state.listHover)
				activated = ActivateListItem(hover, state.listHover, m_extendListSelection);
		}
		else if (previousPress >= 0 && previousPress == hover && definition.elements[hover].type != EElementType::Tabs
		         && !definition.elements[hover].choiceStepper)
			activated = Activate(hover);
		return previousPress >= 0 || !m_inputGroup.empty();
	}
	return hover >= 0 || pressed >= 0 || !m_inputGroup.empty();
}

bool SCanvas::CanFocus(int index) const
{
	if (index < 0)
		return false;
	const SElement& element = definition.elements[index];
	if (!IsFocusable(element) || !IsVisible(index) || !InputGroupContains(index)
	    || (!element.binding.empty() && element.bindingMode == EBindingMode::ModelToView && element.type != EElementType::Button)
	    || (definition.version == 1 && element.type == EElementType::List))
		return false;
	return IsInteractionEnabled(index);
}

bool SCanvas::IsInteractionEnabled(int index) const
{
	for (; index >= 0; index = definition.elements[index].parent)
		if (definition.elements[index].disabled)
			return false;
	return true;
}

bool SCanvas::CanScroll(int index) const
{
	const SElement& element = definition.elements[index];
	return ((element.type == EElementType::List && !element.choiceStepper) || element.layout.mode == ELayout::Scroll)
	    && states[index].visibility.hitTestable && IsVisible(index) && InputGroupContains(index) && IsInteractionEnabled(index);
}

int SCanvas::HitTest(const Vec2& position, bool list) const
{
	if (scale <= 0.0f || !position.IsValid())
		return -1;
	const Vec2 local = ToLayoutPosition(position);
	for (int i = static_cast<int>(definition.elements.size()) - 1; i >= 0; --i)
	{
		const SElement& element = definition.elements[i];
		const int target = !list && element.stateSourceIndex >= 0 ? element.stateSourceIndex : i;
		const bool eligible = list ? CanScroll(i) : CanFocus(target);
		if (eligible && states[i].visibility.hitTestable && states[target].visibility.hitTestable
		    && states[i].opacity > 0 && states[i].visualBounds.Contains(states[i].geometryTransform.Unmap(local))
		    && states[i].visualClip.Contains(local) && MasksContain(i, local))
			return target;
	}
	return -1;
}

bool SCanvas::MasksContain(int index, const Vec2& position) const
{
	for (; index >= 0; index = definition.elements[index].parent)
	{
		const SElement& mask = definition.elements[index];
		const SElementState& visual = states[index];
		if (mask.mask == EMaskShape::Rounded
		    && !visual.visualBounds.ContainsRounded(visual.geometryTransform.Unmap(position), mask.maskRadius * visual.transformScale))
			return false;
	}
	return true;
}

const SElement* SCanvas::Activate(int index)
{
	if (!CanFocus(index))
		return nullptr;
	const SElement& element = definition.elements[index];
	if (element.keySelector)
	{
		states[index].capturingKey = true;
		InvalidatePaint();
		return nullptr;
	}
	if (element.type == EElementType::TextField)
		return nullptr;
	if (element.type == EElementType::ToggleButton)
	{
		SetChecked(index, !element.radioGroup.empty() || !states[index].checked);
	}
	if (element.type == EElementType::Dropdown)
	{
		if (m_dropdown == index)
			m_dropdown = -1;
		else
			OpenChoices(index);
		return nullptr;
	}
	if (element.type == EElementType::Tabs)
	{
		SelectChoice(index, (states[index].selected + 1) % static_cast<int>(element.choices.size()));
		return &element;
	}
	QueueAction(element.action.c_str());
	return &element;
}

void SCanvas::Focus(int index)
{
	if (focus == index)
		return;
	if (focus >= 0)
	{
		if (definition.elements[focus].numeric)
			CommitNumber(focus);
		states[focus].composition.clear();
		states[focus].capturingKey = false;
	}
	m_dropdown = -1;
	previousFocus = focus;
	focus = index;
	Trace("Focus", index, NodeId(previousFocus));
	if (index < 0 || scale <= 0)
		return;
	for (int parent = definition.elements[index].parent; parent >= 0; parent = definition.elements[parent].parent)
	{
		const SElement& container = definition.elements[parent];
		if (container.layout.mode != ELayout::Scroll)
			continue;
		const SElementState& state = states[parent];
		const SRect& target = states[index].bounds;
		const float top = state.bounds.position.y + container.layout.padding.y;
		const float bottom = state.bounds.position.y + state.bounds.size.y - container.layout.padding.w;
		const float shift = target.position.y < top ? target.position.y - top :
			std::max(0.0f, target.position.y + target.size.y - bottom);
		SetScroll(parent, clamp_tpl(state.scroll + shift, 0.0f, state.scrollLimit));
		UpdateLayout();
	}
}

void SCanvas::ResetInitialFocus(const SCanvas* previous)
{
	if (previous)
		SetPointerFocus(previous->m_pointerFocus);
	if (!definition.initialFocus.empty())
		Focus(FindElement(definition.initialFocus.c_str()));
}

void SCanvas::SetPointerFocus(bool pointer)
{
	if (m_pointerFocus != pointer)
	{
		m_pointerFocus = pointer;
		InvalidatePaint();
	}
}

SCanvas::EFocusIndicator SCanvas::GetFocusIndicator(const SElement& element, int focusOwner) const
{
	if (element.focusStroke == false && !highContrast)
		return EFocusIndicator::None;
	if (element.type == EElementType::TextField && !element.keySelector)
		return EFocusIndicator::Outline;
	if (!IsButtonControl(element.type))
		return EFocusIndicator::TopStroke;
	if (!highContrast && element.focusStroke == true)
		return EFocusIndicator::TopStroke;
	const bool previewFocus = m_previewControl == focusOwner && m_controlPreview == EPreviewControlState::Focused;
	return highContrast || !m_pointerFocus || previewFocus ? EFocusIndicator::Outline : EFocusIndicator::None;
}

bool SCanvas::HandleKey(EKey key, bool extendSelection)
{
	if (!HandleControlKey(key, extendSelection))
		return false;
	SetPointerFocus(false);
	return true;
}

bool SCanvas::HandleControlKey(EKey key, bool extendSelection)
{
	UpdateLayout();
	if (key == EKey::Space)
	{
		if (IsSearchingDropdown())
			return false;
		if (m_dropdown < 0)
		{
			if (!CanFocus(focus))
				return false;
			const EElementType type = definition.elements[focus].type;
			if (type != EElementType::Button && type != EElementType::ToggleButton && type != EElementType::Dropdown && type != EElementType::Tabs)
				return false;
		}
		key = EKey::Activate;
	}
	if (key == EKey::Cancel)
	{
		if (IsCapturingKey())
		{
			states[focus].capturingKey = false;
			InvalidatePaint();
			return true;
		}
		if (m_dragList >= 0)
		{
			m_dragList = -1;
			pressed = -1;
			return true;
		}
		if (m_dropdown >= 0)
		{
			if (!m_dropdownComposition.empty())
			{
				m_dropdownComposition.clear();
				InvalidatePaint();
				return true;
			}
			m_dropdown = -1;
			return true;
		}
		if (HasTextFocus() && !states[focus].composition.empty())
		{
			states[focus].composition.clear();
			return true;
		}
		if (!m_modalStack.empty())
		{
			QueueAction("back");
			return true;
		}
		return false;
	}
	if (m_dropdown >= 0 && HandleDropdownKey(key))
		return true;
	if (HasTextFocus() && EditText(key, extendSelection))
		return true;
	if (CanFocus(focus) && definition.elements[focus].type == EElementType::List
	    && !definition.elements[focus].choiceStepper && NavigateList(focus, key, extendSelection))
		return true;
	if ((key == EKey::Left || key == EKey::Right) && CanFocus(focus))
	{
		const SElement& item = definition.elements[focus];
		const int direction = key == EKey::Left ? -1 : 1;
		if (item.type == EElementType::Slider || item.type == EElementType::Scrollbar)
		{
			SElementState& state = states[focus];
			const float delta = direction * (item.step > 0 ? item.step : 0.05f);
			if (item.range && state.adjustUpper)
				SetRange(focus, state.value, std::max(state.value, state.upperValue + delta));
			else
				SetControlValue(focus, state.value + delta);
			return true;
		}
		if ((item.choiceStepper || !item.choices.empty()) && StepChoice(focus, direction))
			return true;
	}
	if (key == EKey::Activate && CanFocus(focus) && definition.elements[focus].choiceStepper)
		return StepChoice(focus, 1);
	if (key == EKey::Activate)
	{
		const int open = m_dropdown;
		if (CanFocus(focus) && definition.elements[focus].range)
		{
			states[focus].adjustUpper = !states[focus].adjustUpper;
			InvalidatePaint();
			return true;
		}
		return Activate(focus) || IsCapturingKey() || open != m_dropdown || !m_inputGroup.empty();
	}
	if (CanFocus(focus))
	{
		const auto& links = definition.elements[focus].focusTargets;
		const int next = key == EKey::Up ? links[0] : key == EKey::Down ? links[1]
			: key == EKey::Left ? links[2] : key == EKey::Right ? links[3] : -1;
		if (CanFocus(next))
		{
			hover = -1;
			Focus(next);
			return true;
		}
	}
	if (key == EKey::Up) key = EKey::Previous;
	if (key == EKey::Down) key = EKey::Next;
	if (key != EKey::Next && key != EKey::Previous)
		return false;
	const auto& order = definition.tabOrder;
	const int count = static_cast<int>(order.size());
	const auto current = std::find(order.begin(), order.end(), focus);
	int next = current == order.end() ? (key == EKey::Next ? count - 1 : 0) : static_cast<int>(current - order.begin());
	for (int i = 0; i < count; ++i)
	{
		next = (next + (key == EKey::Next ? 1 : count - 1)) % count;
		if (CanFocus(order[next]))
		{
			hover = -1;
			Focus(order[next]);
			return true;
		}
	}
	return !m_inputGroup.empty();
}

bool SCanvas::HasTextFocus() const
{
	return CanFocus(focus) && definition.elements[focus].type == EElementType::TextField && !definition.elements[focus].keySelector;
}

bool SCanvas::IsCapturingKey() const
{
	return CanFocus(focus) && states[focus].capturingKey;
}

bool SCanvas::CaptureNamedKey(const char* name)
{
	if (!IsCapturingKey() || !name || !*name || std::strlen(name) > MaxTextBytes)
		return false;
	SElementState& state = states[focus];
	state.text = name;
	state.capturingKey = false;
	QueueAction(definition.elements[focus].action.c_str());
	InvalidatePaint();
	return true;
}

bool SCanvas::IsSearchingDropdown() const
{
	return m_dropdown >= 0 && definition.elements[m_dropdown].searchable;
}

bool SCanvas::CopySelection(string& selected) const
{
	if (!HasTextFocus())
		return false;
	const SElementState& state = states[focus];
	const size_t start = std::min(state.caret, state.selection);
	selected = state.text.substr(start, std::max(state.caret, state.selection) - start);
	return true;
}

void SCanvas::SetCaretFromPoint(int index, const Vec2& pointer, bool extendSelection)
{
	SElementState& state = states[index];
	if (!state.composition.empty())
		return;
	const Vec2 local = (state.geometryTransform.Unmap(ToLayoutPosition(pointer)) - state.visualBounds.position) / state.transformScale;
	if (definition.elements[index].multiline)
	{
		const auto caret = std::min_element(state.multilineCarets.begin(), state.multilineCarets.end(),
			[&local](const STextCaret& a, const STextCaret& b)
			{
				const float first = std::abs(local.y - a.position.y);
				const float second = std::abs(local.y - b.position.y);
				return first == second ? std::abs(local.x - a.position.x) < std::abs(local.x - b.position.x) : first < second;
			});
		if (caret == state.multilineCarets.end())
			return;
		state.caret = caret->offset;
	}
	else
	{
		const auto caret = std::min_element(state.caretPositions.begin(), state.caretPositions.end(),
			[&local](const auto& a, const auto& b) { return std::abs(local.x - a.second) < std::abs(local.x - b.second); });
		if (caret == state.caretPositions.end())
			return;
		state.caret = caret->first;
	}
	if (!extendSelection)
		state.selection = state.caret;
}

bool SCanvas::EditText(EKey key, bool extendSelection)
{
	const SElement& element = definition.elements[focus];
	SElementState& state = states[focus];
	if (element.numeric && (key == EKey::Activate || key == EKey::Submit || key == EKey::Up || key == EKey::Down))
	{
		if (key == EKey::Up || key == EKey::Down)
		{
			const float old = state.value;
			SetControlValue(focus, old + (key == EKey::Up ? 1.0f : -1.0f) * (element.step > 0.0f ? element.step : 1.0f));
			if (old != state.value)
				QueueAction(element.action.c_str());
		}
		else
			CommitNumber(focus);
		return true;
	}
	if (element.multiline && (key == EKey::Activate || key == EKey::Submit))
	{
		if (state.composition.empty())
		{
			if (key == EKey::Submit)
				QueueAction(element.action.c_str());
			else
				HandleText("\n", false);
		}
		return true;
	}
	if (key == EKey::Activate && !element.action.empty())
	{
		if (state.composition.empty())
			QueueAction(element.action.c_str());
		return true;
	}
	if (!element.numeric && (key == EKey::Undo || key == EKey::Redo))
	{
		auto& from = key == EKey::Undo ? state.undoText : state.redoText;
		auto& to = key == EKey::Undo ? state.redoText : state.undoText;
		if (state.composition.empty() && !from.empty())
		{
			SaveTextState(state, to);
			state.text = std::move(from.back().text);
			state.caret = from.back().caret;
			state.selection = from.back().selection;
			from.pop_back();
			ClearTextGeometry(state);
		}
		return true;
	}
	if (element.multiline && (key == EKey::Up || key == EKey::Down || key == EKey::Home || key == EKey::End))
	{
		if (state.composition.empty() && EditMultilinePosition(state, key) && !extendSelection)
			state.selection = state.caret;
		return true;
	}
	if (key != EKey::Left && key != EKey::Right && key != EKey::Backspace && key != EKey::Delete
	    && key != EKey::Home && key != EKey::End && key != EKey::SelectAll)
		return false;
	if (!state.composition.empty())
		return true;
	if (key == EKey::SelectAll)
	{
		state.selection = 0;
		state.caret = state.text.size();
		return true;
	}
	std::vector<size_t> offsets;
	if (!GetGraphemeBoundaries({ state.text.c_str(), state.text.size() }, offsets))
		return true;
	const size_t start = std::min(state.caret, state.selection);
	const size_t end = std::max(state.caret, state.selection);
	const auto current = std::lower_bound(offsets.begin(), offsets.end(), state.caret);
	const size_t left = current == offsets.begin() ? 0 : *std::prev(current);
	const auto after = std::upper_bound(offsets.begin(), offsets.end(), state.caret);
	const size_t right = after == offsets.end() ? state.text.size() : *after;
	if (key == EKey::Backspace || key == EKey::Delete)
	{
		const size_t from = start != end || key == EKey::Delete ? start : left;
		const size_t to = start != end || key == EKey::Backspace ? end : right;
		if (!element.numeric && from != to)
		{
			SaveTextState(state, state.undoText);
			state.redoText.clear();
		}
		state.text.erase(from, to - from);
		state.caret = state.selection = from;
		ClearTextGeometry(state);
	}
	else
	{
		switch (key)
		{
		case EKey::Left: state.caret = start != end && !extendSelection ? start : left; break;
		case EKey::Right: state.caret = start != end && !extendSelection ? end : right; break;
		case EKey::Home: state.caret = 0; break;
		case EKey::End: state.caret = state.text.size(); break;
		default: break;
		}
		if (!extendSelection)
			state.selection = state.caret;
	}
	return true;
}

bool SCanvas::EditMultilinePosition(SElementState& state, EKey key)
{
	const auto current = std::find_if(state.multilineCarets.begin(), state.multilineCarets.end(),
		[&state](const STextCaret& caret) { return caret.offset == state.caret; });
	if (current == state.multilineCarets.end())
	{
		const size_t before = state.caret ? state.text.rfind('\n', state.caret - 1) : string::npos;
		const size_t after = state.text.find('\n', state.caret);
		if (key == EKey::Home)
			state.caret = before == string::npos ? 0 : before + 1;
		else if (key == EKey::End)
			state.caret = after == string::npos ? state.text.size() : after;
		else if (key == EKey::Up && before != string::npos)
			state.caret = before;
		else if (key == EKey::Down && after != string::npos)
			state.caret = after + 1;
		return true;
	}
	const STextCaret* closest = &*current;
	for (const STextCaret& caret : state.multilineCarets)
	{
		if (key == EKey::Home || key == EKey::End)
		{
			if (caret.position.y == current->position.y
			    && (key == EKey::Home ? caret.offset < closest->offset : caret.offset > closest->offset))
				closest = &caret;
			continue;
		}
		if ((key == EKey::Up && caret.position.y >= current->position.y)
		    || (key == EKey::Down && caret.position.y <= current->position.y))
			continue;
		const float currentDistance = std::abs(closest->position.y - current->position.y);
		const float distance = std::abs(caret.position.y - current->position.y);
		if (closest == &*current || distance < currentDistance
		    || (distance == currentDistance
		        && std::abs(caret.position.x - current->position.x) < std::abs(closest->position.x - current->position.x)))
			closest = &caret;
	}
	state.caret = closest->offset;
	return true;
}

bool SCanvas::HandleText(const char* utf8, bool composing)
{
	UpdateLayout();
	if (utf8 && IsSearchingDropdown())
	{
		const size_t length = std::strlen(utf8);
		std::vector<size_t> offsets;
		if (m_dropdownFilter.size() + length <= 128 && GetGraphemeBoundaries({ utf8, length }, offsets))
		{
			if (composing)
				m_dropdownComposition = utf8;
			else
			{
				m_dropdownComposition.clear();
				m_dropdownFilter += utf8;
				FilterChoices();
			}
			InvalidatePaint();
		}
		return true;
	}
	if (!utf8 || !HasTextFocus())
		return false;
	SElementState& state = states[focus];
	const SElement& element = definition.elements[focus];
	const size_t limit = element.multiline ? MaxMultilineTextBytes : MaxTextBytes;
	std::string input(utf8);
	if (element.numeric && std::strspn(input.c_str(), "0123456789.+-eE") != input.size())
		return true;
	if (input.find_first_of("\r\n") != std::string::npos)
	{
		size_t written = 0;
		for (size_t i = 0; i < input.size(); ++i)
		{
			const char c = input[i];
			if (c == '\r' || c == '\n')
			{
				if (c == '\r' && i + 1 < input.size() && input[i + 1] == '\n')
					++i;
				input[written++] = element.multiline ? '\n' : ' ';
			}
			else
				input[written++] = c;
		}
		input.resize(written);
	}
	const size_t length = input.size();
	std::vector<size_t> offsets;
	if (length > limit || !GetGraphemeBoundaries({ input.c_str(), length }, offsets))
		return true;
	if (composing)
	{
		state.composition = input.c_str();
	}
	else
	{
		state.composition.clear();
		const size_t start = std::min(state.caret, state.selection);
		const size_t end = std::max(state.caret, state.selection);
		if (state.text.size() + length - (end - start) <= limit)
		{
			if (!element.numeric && (length || start != end))
			{
				SaveTextState(state, state.undoText);
				state.redoText.clear();
			}
			state.text.replace(start, end - start, input.c_str(), length);
			GetGraphemeBoundaries({ state.text.c_str(), state.text.size() }, offsets);
			const auto next = std::lower_bound(offsets.begin(), offsets.end(), start + length);
			state.caret = state.selection = next == offsets.end() ? state.text.size() : *next;
			ClearTextGeometry(state);
		}
	}
	return true;
}

bool SCanvas::HandleScroll(const Vec2& position, float rows)
{
	UpdateLayout();
	if (!std::isfinite(rows) || !position.IsValid() || rows == 0.0f)
		return false;
	if (m_dropdown >= 0)
	{
		const auto popup = GetChoicePopup();
		const int visible = popup.rows - (IsSearchingDropdown() ? 1 : 0);
		if (visible <= 0)
			return true;
		m_choiceScroll = clamp_tpl(popup.first - static_cast<int>(clamp_tpl(rows, -64.0f, 64.0f)), 0,
			static_cast<int>(m_filteredChoices.size()) - visible);
		m_choiceCursor = clamp_tpl(m_choiceCursor, m_choiceScroll, m_choiceScroll + visible - 1);
		InvalidatePaint();
		return true;
	}
	for (int index = HitTest(position, true); index >= 0; index = definition.elements[index].parent)
	{
		if (!CanScroll(index))
			continue;
		const SElementState& state = states[index];
		const SElement& element = definition.elements[index];
		const float maximum = element.type == EElementType::List ? state.ListScrollLimit(element) : state.scrollLimit;
		const float next = clamp_tpl(state.scroll - rows * element.rowHeight, 0.0f, maximum);
		if (next != state.scroll)
		{
			SetScroll(index, next);
			return true;
		}
	}
	return false;
}

void SCanvas::SetScroll(int index, float scroll)
{
	SElementState& state = states[index];
	if (state.scroll == scroll)
		return;
	state.scroll = scroll;
	if (!m_layoutDirty && definition.version > 1 && definition.elements[index].layout.mode == ELayout::Scroll)
		m_scrolledContainers.push_back(index);
}

bool SCanvas::IsGroupVisible(const SElement& element) const
{
	return element.group.empty() || std::find(m_hiddenGroups.begin(), m_hiddenGroups.end(), element.group) == m_hiddenGroups.end();
}

bool SCanvas::IsVisible(int index) const
{
	return index >= 0 && states[index].visibility.effective == ENodeVisibility::Visible;
}

bool SCanvas::ParticipatesInLayout(int index) const
{
	return index >= 0 && states[index].visibility.effective != ENodeVisibility::Collapsed;
}

bool SCanvas::CanOpenContextMenu(int index) const
{
	return index >= 0 && states[index].visibility.cause == EVisibilityCause::Popup
	       && IsInteractionEnabled(index) && InputGroupContains(index);
}

string SCanvas::EffectiveGroup(int index) const
{
	for (; index >= 0; index = definition.elements[index].parent)
		if (!definition.elements[index].group.empty())
			return definition.elements[index].group;
	return {};
}

bool SCanvas::InputGroupContains(int index) const
{
	if (m_inputGroup.empty())
		return true;
	for (; index >= 0; index = definition.elements[index].parent)
		if (definition.elements[index].group == m_inputGroup)
			return true;
	return false;
}

Vec2 SCanvas::ToLayoutPosition(const Vec2& position) const
{
	return scale > 0 ? (Vec2(position.x * clientSize.x, position.y * clientSize.y) - origin) / scale : Vec2(ZERO);
}

int SCanvas::InspectElement(const Vec2& pointer, bool hitTest)
{
	UpdateLayout();
	if (scale <= 0)
		return -1;
	const Vec2 position = ToLayoutPosition(pointer);
	for (int i = static_cast<int>(states.size()) - 1; i >= 0; --i)
		if (IsVisible(i) && (!hitTest || states[i].visibility.hitTestable)
		    && states[i].opacity > 0 && states[i].visualBounds.Contains(states[i].geometryTransform.Unmap(position))
		    && states[i].visualClip.Contains(position) && MasksContain(i, position))
			return i;
	return -1;
}

int SCanvas::InspectHitTarget(const Vec2& pointer)
{
	UpdateLayout();
	if (scale <= 0.0f)
		return -1;
	return m_dropdown >= 0 ? m_dropdown : HitTest(pointer, false);
}

SCanvas::SChoicePopup SCanvas::GetChoicePopup() const
{
	if (m_dropdown < 0 || scale <= 0.0f)
		return {};
	const SElement& element = definition.elements[m_dropdown];
	const SElementState& state = states[m_dropdown];
	const SRect bounds = state.geometryTransform.Bounds(state.visualBounds);
	const SRect viewport{ -origin / scale, clientSize / scale };
	const int header = element.searchable ? 1 : 0;
	const Vec2 anchor = element.contextOnly ? m_contextPoint : bounds.position + Vec2(0, bounds.size.y);
	const float upperEdge = element.contextOnly ? anchor.y : bounds.position.y;
	const float roomBelow = viewport.position.y + viewport.size.y - anchor.y;
	const float roomAbove = upperEdge - viewport.position.y;
	const float height = std::min(element.rowHeight * state.transformScale, viewport.size.y / (header + 1));
	if (height <= 0.0f)
		return {};
	const float room = std::min(viewport.size.y, std::max(roomBelow, roomAbove));
	const int capacity = static_cast<int>(clamp_tpl(room / height, float(header + 1), float(header + 8))) - header;
	const int count = static_cast<int>(m_filteredChoices.size());
	const int visible = std::min(capacity, count);
	const int rows = visible + header;
	const float total = height * rows;
	const float width = std::min(viewport.size.x, element.contextOnly ? element.size.x : bounds.size.x);
	const float left = clamp_tpl(anchor.x, viewport.position.x, viewport.position.x + viewport.size.x - width);
	const float top = clamp_tpl(roomBelow >= total || roomBelow >= roomAbove ? anchor.y : upperEdge - total,
		viewport.position.y, viewport.position.y + std::max(0.0f, viewport.size.y - total));
	return { { Vec2(left, top), Vec2(width, height) }, rows, std::min(m_choiceScroll, count - visible) };
}

int SCanvas::DropdownChoice(const SChoicePopup& popup, int row) const
{
	if (row < 0 || row >= popup.rows)
		return -1;
	if (row == 0 && IsSearchingDropdown())
		return -2;
	return m_filteredChoices[popup.first + row - (IsSearchingDropdown() ? 1 : 0)];
}

void SCanvas::OpenChoices(int index)
{
	m_dropdown = index;
	m_dropdownFilter.clear();
	m_dropdownComposition.clear();
	FilterChoices();
	if (!definition.elements[index].contextOnly)
		FocusChoice(states[index].selected);
}

void SCanvas::FilterChoices()
{
	m_filteredChoices.clear();
	m_choiceCursor = m_choiceScroll = 0;
	const auto& choices = definition.elements[m_dropdown].choices;
	const string locale = CurrentLocale(*this);
	const std::string needle = CaseFoldAscii(m_dropdownFilter);
	for (size_t i = 0; i < choices.size(); ++i)
		if (needle.empty() || CaseFoldAscii(ResolveChoiceLabel(choices[i], locale)).find(needle) != std::string::npos)
			m_filteredChoices.push_back(static_cast<int>(i));
	InvalidatePaint();
}

bool SCanvas::HandleDropdownKey(EKey key)
{
	if (!m_dropdownComposition.empty())
		return key != EKey::Next && key != EKey::Previous;
	if (key == EKey::Activate || key == EKey::Submit)
	{
		const int selector = m_dropdown;
		m_dropdown = -1;
		if (m_choiceCursor < static_cast<int>(m_filteredChoices.size()))
			SelectChoice(selector, m_filteredChoices[m_choiceCursor]);
		return true;
	}
	if ((key == EKey::Backspace || key == EKey::Delete) && IsSearchingDropdown())
	{
		std::vector<size_t> offsets;
		if (key == EKey::Delete)
			m_dropdownFilter.clear();
		else if (GetGraphemeBoundaries(m_dropdownFilter.c_str(), offsets) && offsets.size() > 1)
			m_dropdownFilter.erase(offsets[offsets.size() - 2]);
		FilterChoices();
		return true;
	}
	switch (key)
	{
	case EKey::Up:   FocusChoice(m_choiceCursor - 1); break;
	case EKey::Down: FocusChoice(m_choiceCursor + 1); break;
	case EKey::Home: FocusChoice(0); break;
	case EKey::End:  FocusChoice(static_cast<int>(m_filteredChoices.size()) - 1); break;
	case EKey::Left:
	case EKey::Right: break;
	default: return false;
	}
	return true;
}

void SCanvas::FocusChoice(int cursor)
{
	if (m_filteredChoices.empty())
		return;
	const auto popup = GetChoicePopup();
	const int visible = std::max(1, popup.rows - (IsSearchingDropdown() ? 1 : 0));
	m_choiceCursor = clamp_tpl(cursor, 0, static_cast<int>(m_filteredChoices.size()) - 1);
	m_choiceScroll = clamp_tpl(popup.first, std::max(0, m_choiceCursor - visible + 1), m_choiceCursor);
	InvalidatePaint();
}

bool SCanvas::PlayAnimation(const char* element, bool reverse)
{
	const int index = FindElement(element);
	if (index < 0 || definition.elements[index].animationDuration <= 0.0f)
		return false;
	const SElement& node = definition.elements[index];
	SElementState& state = states[index];
	if (state.animationDirection == 0 || !state.activeAnimation.empty())
		state.animationTime = reverse ? node.animationDuration : 0.0f;
	else if (reverse && state.animationDirection > 0)
		state.animationTime = AnimationPosition(node.playback, node.animationDuration, state.animationTime, true);
	state.activeAnimation.clear();
	state.animationDirection = reverse ? -1 : 1;
	UpdateLayout();
	UpdateVisuals(0);
	return true;
}

float SCanvas::NamedAnimationDuration(const char* name) const
{
	if (!name || !*name)
		return 0.0f;
	float duration = 0.0f;
	for (const SElement& node : definition.elements)
		for (const SAnimationTrack& track : node.tracks)
			if (track.animation == name)
				duration = std::max(duration, track.keys.back().time);
	return duration;
}

bool SCanvas::PlayNamedAnimation(const char* name, bool reverse)
{
	const float duration = NamedAnimationDuration(name);
	if (duration <= 0.0f)
		return false;
	const auto cue = std::find_if(m_cuePlayback.begin(), m_cuePlayback.end(), [name](const auto& clip) { return clip.animation == name; });
	if (cue != m_cuePlayback.end())
		m_cuePlayback.erase(cue);
	if (m_playback == ECanvasPlaybackState::Live && std::any_of(definition.cues.begin(), definition.cues.end(),
	    [name](const SAnimationCue& entry) { return entry.animation == name; }))
		m_cuePlayback.push_back({ name, duration, reverse ? duration : 0.0f, reverse });
	for (size_t i = 0; i < states.size(); ++i)
	{
		const SElement& node = definition.elements[i];
		SElementState& state = states[i];
		if (std::none_of(node.tracks.begin(), node.tracks.end(), [name](const SAnimationTrack& track) { return track.animation == name; }))
			continue;
		state.activeAnimation = name;
		state.animationFromInteraction = false;
		state.activeAnimationDuration = duration;
		state.animationTime = reverse ? duration : 0.0f;
		state.animationDirection = reverse ? -1 : 1;
	}
	UpdateLayout();
	UpdateVisuals(0.0f);
	InvalidatePaint();
	return true;
}

void SCanvas::UpdateAnimationCues(float deltaTime)
{
	if (deltaTime <= 0.0f || m_playback != ECanvasPlaybackState::Live)
		return;
	for (auto it = m_cuePlayback.begin(); it != m_cuePlayback.end();)
	{
		SCuePlayback& clip = *it;
		if (std::none_of(states.begin(), states.end(), [&clip](const SElementState& state)
		    { return state.activeAnimation == clip.animation; }))
		{
			it = m_cuePlayback.erase(it);
			continue;
		}
		const float previous = clip.time;
		clip.time = clip.reverse ? std::max(0.0f, previous - deltaTime) : std::min(clip.duration, previous + deltaTime);
		const auto emit = [&](const SAnimationCue& cue)
		{
			if (cue.animation != clip.animation)
				return;
			const bool crossed = clip.reverse
				? cue.time >= clip.time && (cue.time < previous || (clip.initial && cue.time == previous))
				: cue.time <= clip.time && (cue.time > previous || (clip.initial && cue.time == previous));
			if (crossed)
				QueueAction(cue.action.c_str());
		};
		if (clip.reverse)
			std::for_each(definition.cues.rbegin(), definition.cues.rend(), emit);
		else
			std::for_each(definition.cues.begin(), definition.cues.end(), emit);
		clip.initial = false;
		it = (clip.reverse ? clip.time == 0.0f : clip.time == clip.duration) ? m_cuePlayback.erase(it) : std::next(it);
	}
}

bool SCanvas::PreviewNamedAnimation(const char* name)
{
	if (!name)
		return false;
	const float duration = NamedAnimationDuration(name);
	if (*name && duration <= 0.0f)
		return false;
	m_previewAnimation = name;
	m_namedPreviewDuration = duration;
	SetPlayback(ECanvasPlaybackState::Paused, 0.0f);
	return true;
}

float SCanvas::PreviewAnimationDuration() const
{
	return m_previewAnimation.empty() ? definition.animationDuration : m_namedPreviewDuration;
}

bool SCanvas::PreviewAnimationLoops() const
{
	return m_previewAnimation.empty() && definition.hasLoopingAnimation;
}

void SCanvas::SetPlayback(ECanvasPlaybackState state, float time)
{
	if (time >= 0.0f)
		m_playhead = time;
	else if (m_playback == ECanvasPlaybackState::Live
	         || (state == ECanvasPlaybackState::Playing && !PreviewAnimationLoops() && m_playhead >= PreviewAnimationDuration()))
		m_playhead = 0.0;
	m_playback = state;
	if (state != ECanvasPlaybackState::Live)
		m_cuePlayback.clear();
	lastDrawTime = CTimeValue();
	UpdateLayout();
	UpdateVisuals(0.0f);
	InvalidatePaint();
}

SCanvasPlaybackInfo SCanvas::Playback() const
{
	const float duration = PreviewAnimationDuration();
	const bool looping = PreviewAnimationLoops();
	float time = static_cast<float>(std::min(m_playhead, static_cast<double>(duration)));
	if (looping && duration > 0.0f && m_playhead > duration)
		time = static_cast<float>(std::fmod(m_playhead, duration));
	return { time, duration, looping, m_playback };
}

int SCanvas::HitChoice(const Vec2& pointer) const
{
	const Vec2 position = ToLayoutPosition(pointer);
	const auto popup = GetChoicePopup();
	for (int i = 0; i < popup.rows; ++i)
		if (popup.RowBounds(i).Contains(position))
			return DropdownChoice(popup, i);
	return -1;
}

void SCanvas::SelectChoice(int index, int choice)
{
	const SElement& element = definition.elements[index];
	if (choice < 0 || choice >= static_cast<int>(element.choices.size()) || choice == states[index].selected)
	{
		if (element.contextOnly && choice >= 0 && choice < static_cast<int>(element.choices.size()))
			QueueAction(element.action.c_str());
		return;
	}
	SetChoiceIndex(index, choice);
	QueueAction(element.action.c_str());
}

void SCanvas::SetChoiceIndex(int index, int choice)
{
	if (states[index].selected == choice)
		return;
	states[index].selected = choice;
	InvalidatePaint();
	if (definition.elements[index].choiceAffectsVisibility)
		RefreshVisibility();
}

bool SCanvas::StepChoice(int index, int direction)
{
	const SElement& element = definition.elements[index];
	SElementState& state = states[index];
	if (element.type == EElementType::ToggleButton)
		return Activate(index) != nullptr;
	if (element.type == EElementType::List)
	{
		const int count = static_cast<int>(state.items.size());
		if (!count)
			return false;
		const auto selected = std::find_if(state.items.begin(), state.items.end(),
			[&state](const auto& item) { return item.key == state.selectedRow; });
		const int position = selected == state.items.end() ? 0 : static_cast<int>(selected - state.items.begin());
		state.selectedRow = state.items[(position + count + direction) % count].key;
		InvalidatePaint();
		QueueAction(element.action.c_str());
		return true;
	}
	const int count = static_cast<int>(element.choices.size());
	if (!count)
		return false;
	SelectChoice(index, (state.selected + count + direction) % count);
	return true;
}

void SCanvas::SetControlValue(int index, float value)
{
	const SElement& element = definition.elements[index];
	SElementState& state = states[index];
	if (element.numeric)
	{
		state.value = clamp_tpl(value, element.numberMin, element.numberMax);
		state.text.Format("%.7g", state.value);
		state.caret = state.selection = state.text.size();
		state.composition.clear();
		ClearTextGeometry(state);
		InvalidatePaint();
		return;
	}
	float next = SnapSliderValue(value, element.step);
	if (element.range)
		next = std::min(next, state.upperValue);
	if (state.value != next)
	{
		state.value = next;
		InvalidatePaint();
	}
	if (element.type != EElementType::Scrollbar)
		return;
	const int target = FindElement(element.target.c_str());
	if (target < 0)
		return;
	const SElementState& scrolled = states[target];
	const SElement& definition = this->definition.elements[target];
	const float maximum = definition.type == EElementType::List ? scrolled.ListScrollLimit(definition) : scrolled.scrollLimit;
	SetScroll(target, state.value * maximum);
}

bool SCanvas::SetRange(int index, float lower, float upper)
{
	if (index < 0 || !definition.elements[index].range || !std::isfinite(lower) || !std::isfinite(upper) || lower > upper)
		return false;
	SElementState& state = states[index];
	const float capped = SnapSliderValue(upper, definition.elements[index].step);
	if (state.upperValue != capped)
	{
		state.upperValue = capped;
		InvalidatePaint();
	}
	SetControlValue(index, lower);
	return true;
}

void SCanvas::CommitNumber(int index)
{
	SElementState& state = states[index];
	char* end = nullptr;
	const char* const start = state.text.c_str();
	const float old = state.value;
	const float value = std::strtof(start, &end);
	SetControlValue(index, end != start && !*end && std::isfinite(value) ? value : old);
	if (old != state.value)
		QueueAction(definition.elements[index].action.c_str());
}

void SCanvas::SetChecked(int index, bool checked)
{
	SElementState& state = states[index];
	const string& group = definition.elements[index].radioGroup;
	bool visibilityChanged = false;
	if (checked && !group.empty())
	{
		for (size_t i = 0; i < states.size(); ++i)
			if (i != static_cast<size_t>(index) && states[i].checked && definition.elements[i].radioGroup == group)
			{
				states[i].checked = false;
				visibilityChanged |= definition.elements[i].choiceAffectsVisibility;
				InvalidatePaint();
			}
	}
	if (state.checked != checked)
	{
		state.checked = checked;
		InvalidatePaint();
		visibilityChanged |= definition.elements[index].choiceAffectsVisibility;
	}
	if (visibilityChanged)
		RefreshVisibility();
}

int SCanvas::FindBinding(const char* name) const
{
	if (!name || !*name)
		return -1;
	const auto found = std::find_if(definition.elements.begin(), definition.elements.end(),
		[name](const SElement& element) { return element.binding == name; });
	return found == definition.elements.end() ? -1 : static_cast<int>(found - definition.elements.begin());
}

bool SCanvas::SetBinding(const char* name, const SBindingValue& value)
{
	if (!name || !*name)
		return false;
	const auto& inputs = definition.animationInputs;
	const auto input = std::find(inputs.begin(), inputs.end(), name);
	if (input != inputs.end())
	{
		if (value.type != EBindingType::Number || !std::isfinite(value.number))
			return false;
		float& current = m_animationInputs[input - inputs.begin()];
		const float normalized = clamp_tpl(value.number, 0.0f, 1.0f);
		if (current != normalized)
		{
			current = normalized;
			UpdateLayout();
			UpdateVisuals(0.0f);
			InvalidatePaint();
		}
		return true;
	}
	const int index = FindBinding(name);
	if (index < 0 || BindingType(definition.elements[index]) != value.type)
		return false;
	SElementState& state = states[index];
	const auto& choices = definition.elements[index].choices;
	switch (value.type)
	{
	case EBindingType::Toggle:
		SetChecked(index, value.toggle);
		break;
	case EBindingType::Number:
	{
		const SElement& element = definition.elements[index];
		const float number = (value.number - element.bindingOffset) / element.bindingScale;
		if (!std::isfinite(number))
			return false;
		SetControlValue(index, number);
		break;
	}
	case EBindingType::Text:
		if (value.text.size() > (definition.elements[index].multiline ? MaxMultilineTextBytes : MaxTextBytes))
			return false;
		if (!choices.empty())
		{
			const auto choice = std::find_if(choices.begin(), choices.end(),
				[&value](const auto& item) { return item.id == value.text; });
			if (choice == choices.end())
				return false;
			SetChoiceIndex(index, static_cast<int>(choice - choices.begin()));
		}
		else if (state.text != value.text)
		{
			std::vector<size_t> offsets;
			if (!GetGraphemeBoundaries({ value.text.c_str(), value.text.size() }, offsets))
				return false;
			state.text = value.text.c_str();
			state.selection = state.caret = state.text.size();
			state.composition.clear();
			state.undoText.clear();
			state.redoText.clear();
			ClearTextGeometry(state);
			InvalidatePaint();
		}
		break;
	}
	return true;
}

bool SCanvas::GetBinding(const char* name, SBindingValue& value) const
{
	if (!name || !*name)
		return false;
	const auto& inputs = definition.animationInputs;
	const auto input = std::find(inputs.begin(), inputs.end(), name);
	if (input != inputs.end())
	{
		value = SBindingValue::Number(m_animationInputs[input - inputs.begin()]);
		return true;
	}
	const int index = FindBinding(name);
	if (index < 0)
		return false;
	const SElement& item = definition.elements[index];
	const SElementState& state = states[index];
	value.type = BindingType(item);
	value.number = state.value * item.bindingScale + item.bindingOffset;
	value.toggle = state.checked;
	value.text = item.choices.empty() ? state.text : item.choices[state.selected].id;
	return true;
}

void SCanvas::SetGroupVisible(const char* group, bool visible)
{
	if (!group || !*group)
		return;
	const auto found = std::find(m_hiddenGroups.begin(), m_hiddenGroups.end(), group);
	if (visible && found != m_hiddenGroups.end())
		m_hiddenGroups.erase(found);
	else if (!visible && found == m_hiddenGroups.end())
		m_hiddenGroups.push_back(group);
	else
		return;
	RefreshVisibility();
}

void SCanvas::RefreshVisibility()
{
	m_layoutDirty = true;
	UpdateLayout();
	InvalidatePaint();
	if (m_dropdown >= 0 && !CanFocus(m_dropdown) && !CanOpenContextMenu(m_dropdown))
		m_dropdown = -1;
	if (!CanFocus(hover) || !states[hover].visibility.hitTestable)
		hover = -1;
	if (pressed >= 0 && (!CanFocus(pressed) || !states[pressed].visibility.hitTestable))
	{
		states[pressed].draggingValue = false;
		pressed = -1;
	}
	if (m_dragList >= 0 && (!CanFocus(m_dragList) || !states[m_dragList].visibility.hitTestable))
		m_dragList = -1;
	if (!CanFocus(focus))
		Focus(-1);
}

bool SCanvas::SetNodeVisibility(int index, ENodeVisibility visibility, bool preview)
{
	if (index < 0 || index >= static_cast<int>(states.size()) || visibility > ENodeVisibility::Collapsed)
		return false;
	SElementState& state = states[index];
	ENodeVisibility& current = preview ? state.previewVisibility : state.visibilityOverride;
	if (current != visibility)
	{
		current = visibility;
		RefreshVisibility();
	}
	return true;
}

bool SCanvas::SetControlStatePreview(int index, EPreviewControlState state)
{
	if (state > EPreviewControlState::Disabled || (state != EPreviewControlState::Live && (index < 0 || index >= static_cast<int>(states.size()))))
		return false;
	const int control = state == EPreviewControlState::Live ? -1 : index;
	if (m_previewControl == control && m_controlPreview == state)
		return true;
	m_previewControl = control;
	m_controlPreview = state;
	UpdateLayout();
	UpdateVisuals(0.0f);
	InvalidatePaint();
	return true;
}

SCanvas::SVisualInteraction SCanvas::VisualInteraction(int index) const
{
	if (m_previewControl != index)
		return { hover == index, focus == index, pressed == index, states[index].checked, definition.elements[index].disabled };
	return { m_controlPreview == EPreviewControlState::Hovered, m_controlPreview == EPreviewControlState::Focused,
		m_controlPreview == EPreviewControlState::Pressed, m_controlPreview == EPreviewControlState::Checked,
		m_controlPreview == EPreviewControlState::Disabled };
}

bool SCanvas::SetPreviewVisibility(const SNodePreviewVisibility* overrides, size_t count)
{
	if (!overrides && count)
		return false;
	for (size_t i = 0; i < count; ++i)
		if (overrides[i].visibility > ENodeVisibility::Collapsed)
			return false;
	for (SElementState& state : states)
		state.previewVisibility = ENodeVisibility::Inherit;
	for (size_t i = 0; i < count; ++i)
		if (const int index = FindElement(overrides[i].element); index >= 0)
			states[index].previewVisibility = overrides[i].visibility;
	RefreshVisibility();
	return true;
}

void SCanvas::SetInputGroup(const char* group)
{
	const string scope = group ? group : "";
	if (scope == m_inputGroup && m_modalStack.empty())
		return;
	m_modalStack.clear();
	if (m_inputGroup.empty())
		m_savedFocus = focus;
	SwitchInputGroup(scope, scope.empty() ? m_savedFocus : -1);
}

bool SCanvas::PushInputGroup(const char* group)
{
	if (!group || !*group || m_modalStack.size() >= 16)
		return false;
	m_modalStack.emplace_back(m_inputGroup, focus);
	SwitchInputGroup(group, -1);
	return true;
}

bool SCanvas::PopInputGroup()
{
	if (m_modalStack.empty())
		return false;
	const auto previous = std::move(m_modalStack.back());
	m_modalStack.pop_back();
	SwitchInputGroup(previous.first, previous.second);
	return true;
}

void SCanvas::SwitchInputGroup(const string& scope, int focusIndex)
{
	m_inputGroup = scope;
	hover = pressed = -1;
	m_dropdown = -1;
	m_dragList = -1;
	m_actions.clear();
	m_listActions.clear();
	Focus(CanFocus(focusIndex) ? focusIndex : -1);
	if (!m_inputGroup.empty() && focus < 0)
		HandleControlKey(EKey::Next, false);
}

bool SCanvas::ConsumeAction(const char* action)
{
	if (!action || !*action)
		return false;
	const auto found = std::find(m_actions.begin(), m_actions.end(), action);
	if (found == m_actions.end())
		return false;
	m_actions.erase(found);
	return true;
}

void SCanvas::QueueAction(const char* action)
{
	if (action && *action && m_actions.size() < 64)
	{
		m_actions.emplace_back(action);
		Trace("Action", focus, action);
	}
}

const char* SCanvas::NodeId(int index) const
{
	return index >= 0 && index < static_cast<int>(definition.elements.size()) ? definition.elements[index].id.c_str() : "";
}

void SCanvas::Trace(const char* event, int target, const char* detail, const Vec2& pointer)
{
	if (!trace || !trace->enabled)
		return;
	if (trace->events.size() == 128)
		trace->events.pop_front();
	const double now = gEnv->pTimer ? gEnv->pTimer->GetAsyncTime().GetSeconds() : 0.0;
	trace->events.push_back({ now, event, NodeId(target), detail, pointer });
}

string SCanvas::PopAction()
{
	if (m_actions.empty())
		return {};
	string action = std::move(m_actions.front());
	m_actions.pop_front();
	return action;
}

int SCanvas::FindElement(const char* id) const
{
	if (id && *id)
	{
		const auto found = std::find_if(definition.elements.begin(), definition.elements.end(),
			[id](const SElement& element) { return element.id == id; });
		if (found != definition.elements.end())
			return static_cast<int>(found - definition.elements.begin());
	}
	return -1;
}

string CurrentLocale(const SCanvas& canvas)
{
	if (!canvas.locale.empty())
		return canvas.locale;
	const ICVar* localeOverride = gEnv && gEnv->pConsole ? gEnv->pConsole->GetCVar("ui_gameui_locale") : nullptr;
	if (localeOverride && *localeOverride->GetString())
		return localeOverride->GetString();
	const ILocalizationManager* manager = gEnv && gEnv->pSystem ? gEnv->pSystem->GetLocalizationManager() : nullptr;
	return manager ? string(manager->GetLanguageISOCode()) : string();
}

string ResolveLabel(const string& value, const string& locale)
{
	if (value.empty() || value[0] != '@' || !gEnv || !gEnv->pSystem)
		return value;
	ILocalizationManager* manager = gEnv->pSystem->GetLocalizationManager();
	const bool english = locale == "en" || locale == "en-US" || locale == "en-GB";
	string translated;
	return manager && manager->LocalizeLabel(value.c_str(), translated, english) && !translated.empty() ? translated : value;
}

static const string& TranslateLiteral(const string& text, const TTranslations& translations, const string& locale)
{
	if (translations.empty())
		return text;
	const string language = locale.substr(0, locale.find_first_of("-_"));
	const string* fallback = &text;
	for (const auto& translation : translations)
	{
		if (translation.first.CompareNoCase(locale.c_str()) == 0)
			return translation.second;
		if (translation.first.CompareNoCase(language.c_str()) == 0
		    || (language.CompareNoCase("zh") == 0 && locale.size() == 2 && translation.first.CompareNoCase("zh-CN") == 0))
			fallback = &translation.second;
	}
	return *fallback;
}

string ResolveChoiceLabel(const SChoice& choice, const string& locale)
{
	return ResolveLabel(TranslateLiteral(choice.text, choice.translations, locale), locale);
}

string SCanvas::ResolveTooltip(const string& locale) const
{
	for (int index : { hover, focus })
	{
		if (!CanFocus(index))
			continue;
		const SElement& element = definition.elements[index];
		const string& tooltip = TranslateLiteral(element.tooltip, element.tooltipTranslations, locale);
		if (!tooltip.empty())
			return ResolveLabel(tooltip, locale);
	}
	return {};
}

string ResolveText(const string& locale, const SElement& element, const SElementState& state, bool checked)
{
	const string* value = &state.text;
	if (checked && !element.checkedText.empty())
		value = &TranslateLiteral(element.checkedText, element.checkedTranslations, locale);
	else if (state.text == element.text)
		value = &TranslateLiteral(state.text, element.translations, locale);
	const string pattern = ResolveLabel(*value, locale);
	if (state.textParameters.empty())
		return pattern;
	string result;
	size_t start = 0;
	for (size_t opening = pattern.find('{', start); opening != string::npos; opening = pattern.find('{', start))
	{
		const size_t closing = pattern.find('}', opening + 1);
		if (closing == string::npos)
			break;
		const string name = pattern.substr(opening + 1, closing - opening - 1);
		const auto parameter = std::find_if(state.textParameters.begin(), state.textParameters.end(),
			[&name](const auto& item) { return item.first == name; });
		result += pattern.substr(start, opening - start);
		result += parameter != state.textParameters.end() ? parameter->second : pattern.substr(opening, closing - opening + 1);
		start = closing + 1;
		if (result.size() > MaxTextBytes)
			return pattern;
	}
	result += pattern.substr(start);
	return result.size() <= MaxTextBytes ? result : pattern;
}
}
