#include "StdAfx.h"
#include "Canvas.h"
#include "UnicodeGraphemes.h"

#include <CrySystem/XML/IXml.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

namespace Cry::GameUI
{
SCanvas::SCanvas(std::shared_ptr<const SCanvasDefinition> compiled)
	: asset(std::move(compiled))
	, definition(*asset)
	, states(definition.elements.size())
{
	for (size_t i = 0; i < states.size(); ++i)
	{
		const SElement& element = definition.elements[i];
		states[i].text = element.text;
		states[i].value = element.value;
		states[i].checked = element.startsChecked;
		if (element.rowTemplate)
			states[i].row = std::make_unique<SCanvas>(element.rowTemplate);
		states[i].caret = states[i].selection = states[i].text.size();
		if (!element.choices.empty())
		{
			const auto choice = std::find_if(element.choices.begin(), element.choices.end(),
				[&element](const auto& value) { return value.first == element.text; });
			states[i].selected = choice == element.choices.end() ? 0 : static_cast<int>(choice - element.choices.begin());
		}
		if (element.startsHidden && !element.group.empty() && IsGroupVisible(element))
			m_hiddenGroups.push_back(element.group);
	}
}

bool SCanvas::HandlePointer(EPointerEvent event, const Vec2& position, const SElement*& activated)
{
	activated = nullptr;
	UpdateLayout();
	if (event == EPointerEvent::Cancel || event == EPointerEvent::Leave)
	{
		hover = -1;
		if (event == EPointerEvent::Cancel)
		{
			pressed = -1;
			m_dropdown = -1;
			if (focus >= 0)
				states[focus].composition.clear();
		}
		return false;
	}
	if (m_dropdown >= 0 && event == EPointerEvent::Press)
	{
		const int choice = HitChoice(position);
		const int dropdown = m_dropdown;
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
	if (event == EPointerEvent::Press)
	{
		pressed = hover;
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
		const EElementType type = definition.elements[captured].type;
		const SRect& bounds = states[captured].visualBounds;
		const Vec2 local = ToLayoutPosition(position) - bounds.position;
		if (type == EElementType::Slider && bounds.size.x > 0)
			SetControlValue(captured, local.x / bounds.size.x);
		if (type == EElementType::Scrollbar && bounds.size.y > 0)
			SetControlValue(captured, local.y / bounds.size.y);
		if (type == EElementType::Tabs && event == EPointerEvent::Release
		    && hover == captured && bounds.size.x > 0)
			SelectChoice(captured, static_cast<int>(local.x / bounds.size.x * definition.elements[captured].choices.size()));
	}
	if (event == EPointerEvent::Release)
	{
		const int previousPress = pressed;
		pressed = -1;
		if (previousPress >= 0 && previousPress == hover && definition.elements[hover].type == EElementType::List)
		{
			SElementState& state = states[hover];
			const float y = (ToLayoutPosition(position).y - state.visualBounds.position.y) / state.transformScale + state.scroll;
			const size_t row = static_cast<size_t>(y / definition.elements[hover].rowHeight);
			if (row < state.items.size())
			{
				state.selectedRow = state.items[row].first;
				activated = Activate(hover);
			}
		}
		else if (previousPress >= 0 && previousPress == hover && definition.elements[hover].type != EElementType::Tabs)
			activated = Activate(hover);
		return previousPress >= 0 || !m_inputGroup.empty();
	}
	return hover >= 0 || pressed >= 0 || !m_inputGroup.empty();
}

bool SCanvas::IsFocusable(const SElement& element)
{
	return element.type == EElementType::Button || element.type == EElementType::ToggleButton
	       || element.type == EElementType::TextField || element.type == EElementType::Slider
	       || element.type == EElementType::Dropdown || element.type == EElementType::Tabs
	       || element.type == EElementType::Scrollbar || (element.type == EElementType::List && !element.action.empty());
}

bool SCanvas::CanFocus(int index) const
{
	if (index < 0)
		return false;
	const SElement& element = definition.elements[index];
	if (!IsFocusable(element) || !IsVisible(index) || !InputGroupContains(index)
	    || (definition.version == 1 && element.type == EElementType::List))
		return false;
	for (; index >= 0; index = definition.elements[index].parent)
		if (definition.elements[index].disabled)
			return false;
	return true;
}

int SCanvas::HitTest(const Vec2& position, bool list) const
{
	if (scale <= 0.0f || !position.IsValid())
		return -1;
	const Vec2 local = ToLayoutPosition(position);
	for (int i = static_cast<int>(definition.elements.size()) - 1; i >= 0; --i)
	{
		const SElement& element = definition.elements[i];
		const bool eligible = list ? (element.type == EElementType::List || element.layout.mode == ELayout::Scroll)
		                               && IsVisible(i) && InputGroupContains(i) : CanFocus(i);
		if (eligible && states[i].opacity > 0 && states[i].visualBounds.Contains(local) && states[i].visualClip.Contains(local))
			return i;
	}
	return -1;
}

const SElement* SCanvas::Activate(int index)
{
	if (!CanFocus(index))
		return nullptr;
	const SElement& element = definition.elements[index];
	if (element.type == EElementType::TextField)
		return nullptr;
	if (element.type == EElementType::ToggleButton)
		states[index].checked = !states[index].checked;
	if (element.type == EElementType::Dropdown)
	{
		m_dropdown = m_dropdown == index ? -1 : index;
		return nullptr;
	}
	if (element.type == EElementType::Tabs)
	{
		SelectChoice(index, (states[index].selected + 1) % static_cast<int>(element.choices.size()));
		return &element;
	}
	if (!element.action.empty() && m_actions.size() < 64)
		m_actions.push_back(element.action);
	return &element;
}

void SCanvas::Focus(int index)
{
	if (focus == index)
		return;
	if (focus >= 0)
		states[focus].composition.clear();
	m_dropdown = -1;
	focus = index;
	if (index < 0 || scale <= 0)
		return;
	const SRect target = states[index].bounds;
	for (int parent = definition.elements[index].parent; parent >= 0; parent = definition.elements[parent].parent)
	{
		const SElement& container = definition.elements[parent];
		if (container.layout.mode != ELayout::Scroll)
			continue;
		SElementState& state = states[parent];
		const float top = state.bounds.position.y + container.layout.padding.y;
		const float bottom = state.bounds.position.y + state.bounds.size.y - container.layout.padding.w;
		const float shift = target.position.y < top ? target.position.y - top :
			std::max(0.0f, target.position.y + target.size.y - bottom);
		const float next = clamp_tpl(state.scroll + shift, 0.0f, state.scrollLimit);
		m_layoutDirty |= state.scroll != next;
		state.scroll = next;
	}
}

bool SCanvas::HandleKey(EKey key, bool extendSelection)
{
	UpdateLayout();
	if (key == EKey::Cancel)
	{
		if (m_dropdown >= 0)
		{
			m_dropdown = -1;
			return true;
		}
		if (HasTextFocus() && !states[focus].composition.empty())
		{
			states[focus].composition.clear();
			return true;
		}
		return false;
	}
	if (HasTextFocus() && EditText(key, extendSelection))
		return true;
	if ((key == EKey::Left || key == EKey::Right) && CanFocus(focus))
	{
		const SElement& item = definition.elements[focus];
		const int direction = key == EKey::Left ? -1 : 1;
		if (item.type == EElementType::Slider || item.type == EElementType::Scrollbar)
		{
			SetControlValue(focus, states[focus].value + direction * (item.step > 0 ? item.step : 0.05f));
			return true;
		}
		if (!item.choices.empty())
		{
			const int count = static_cast<int>(item.choices.size());
			SelectChoice(focus, (states[focus].selected + count + direction) % count);
			return true;
		}
	}
	if (key == EKey::Activate)
		return Activate(focus) || !m_inputGroup.empty();
	if (key != EKey::Next && key != EKey::Previous)
		return false;
	const int count = static_cast<int>(definition.elements.size());
	int next = focus >= 0 ? focus : (key == EKey::Next ? count - 1 : 0);
	for (int i = 0; i < count; ++i)
	{
		next = (next + (key == EKey::Next ? 1 : count - 1)) % count;
		if (CanFocus(next))
		{
			Focus(next);
			return true;
		}
	}
	return !m_inputGroup.empty();
}

bool SCanvas::HasTextFocus() const
{
	return CanFocus(focus) && definition.elements[focus].type == EElementType::TextField;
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
	if (state.caretPositions.empty() || !state.composition.empty())
		return;
	const float x = (ToLayoutPosition(pointer).x - state.visualBounds.position.x) / state.transformScale;
	const auto caret = std::min_element(state.caretPositions.begin(), state.caretPositions.end(),
		[x](const auto& a, const auto& b) { return std::abs(x - a.second) < std::abs(x - b.second); });
	state.caret = caret->first;
	if (!extendSelection)
		state.selection = state.caret;
}

bool SCanvas::EditText(EKey key, bool extendSelection)
{
	if (key != EKey::Left && key != EKey::Right && key != EKey::Backspace && key != EKey::Delete
	    && key != EKey::Home && key != EKey::End && key != EKey::SelectAll)
		return false;
	SElementState& state = states[focus];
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
		state.text.erase(from, to - from);
		state.caret = state.selection = from;
		state.caretPositions.clear();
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

bool SCanvas::HandleText(const char* utf8, bool composing)
{
	UpdateLayout();
	if (!utf8 || !HasTextFocus())
		return false;
	SElementState& state = states[focus];
	const size_t length = std::strlen(utf8);
	std::vector<size_t> offsets;
	if (length > MaxTextBytes || !GetGraphemeBoundaries({ utf8, length }, offsets))
		return true;
	if (composing)
	{
		state.composition = utf8;
	}
	else
	{
		state.composition.clear();
		const size_t start = std::min(state.caret, state.selection);
		const size_t end = std::max(state.caret, state.selection);
		if (state.text.size() + length - (end - start) <= MaxTextBytes)
		{
			state.text.replace(start, end - start, utf8, length);
			GetGraphemeBoundaries({ state.text.c_str(), state.text.size() }, offsets);
			const auto next = std::lower_bound(offsets.begin(), offsets.end(), start + length);
			state.caret = state.selection = next == offsets.end() ? state.text.size() : *next;
			state.caretPositions.clear();
		}
	}
	return true;
}

bool SCanvas::HandleScroll(const Vec2& position, float rows)
{
	UpdateLayout();
	const int index = HitTest(position, true);
	if (index < 0 || !std::isfinite(rows))
		return false;
	SElementState& state = states[index];
	const SElement& element = definition.elements[index];
	const float maximum = element.type == EElementType::List ?
		std::max(0.0f, state.items.size() * element.rowHeight - state.bounds.size.y) : state.scrollLimit;
	const float next = std::max(0.0f, std::min(maximum, state.scroll - rows * element.rowHeight));
	m_layoutDirty |= element.type != EElementType::List && next != state.scroll;
	state.scroll = next;
	return true;
}

bool SCanvas::IsGroupVisible(const SElement& element) const
{
	if (element.group.empty())
		return !element.startsHidden;
	return std::find(m_hiddenGroups.begin(), m_hiddenGroups.end(), element.group) == m_hiddenGroups.end();
}

bool SCanvas::IsVisible(int index) const
{
	return index >= 0 && states[index].visible;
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

int SCanvas::InspectElement(const Vec2& pointer)
{
	UpdateLayout();
	if (scale <= 0)
		return -1;
	const Vec2 position = ToLayoutPosition(pointer);
	for (int i = static_cast<int>(states.size()) - 1; i >= 0; --i)
		if (states[i].visible && states[i].opacity > 0 && states[i].visualBounds.Contains(position) && states[i].visualClip.Contains(position))
			return i;
	return -1;
}

SRect SCanvas::ChoiceBounds(int index, int choice) const
{
	const SRect& bounds = states[index].visualBounds;
	const float height = definition.elements[index].rowHeight * states[index].transformScale;
	const float total = height * definition.elements[index].choices.size();
	const Vec2 position = bounds.position + Vec2(0, bounds.position.y + bounds.size.y + total <= clientSize.y / scale
		? bounds.size.y + choice * height : -total + choice * height);
	return { position, Vec2(bounds.size.x, height) };
}

bool SCanvas::PlayAnimation(const char* element, bool reverse)
{
	const int index = FindElement(element);
	if (index < 0 || definition.elements[index].tracks.empty())
		return false;
	SElementState& state = states[index];
	if (state.animationDirection == 0)
		state.animationTime = reverse ? definition.elements[index].animationDuration : 0.0f;
	state.animationDirection = reverse ? -1 : 1;
	UpdateLayout();
	UpdateVisuals(0);
	return true;
}

int SCanvas::HitChoice(const Vec2& pointer) const
{
	const Vec2 position = ToLayoutPosition(pointer);
	for (int i = 0; i < static_cast<int>(definition.elements[m_dropdown].choices.size()); ++i)
		if (ChoiceBounds(m_dropdown, i).Contains(position))
			return i;
	return -1;
}

void SCanvas::SelectChoice(int index, int choice)
{
	const SElement& element = definition.elements[index];
	if (choice < 0 || choice >= static_cast<int>(element.choices.size()) || choice == states[index].selected)
		return;
	states[index].selected = choice;
	if (!element.action.empty() && m_actions.size() < 64)
		m_actions.push_back(element.action);
}

void SCanvas::SetControlValue(int index, float value)
{
	const SElement& element = definition.elements[index];
	SElementState& state = states[index];
	value = clamp_tpl(value, 0.0f, 1.0f);
	state.value = element.step > 0.0f && value < 1.0f
		? clamp_tpl(std::round(value / element.step) * element.step, 0.0f, 1.0f) : value;
	if (element.type != EElementType::Scrollbar)
		return;
	const int target = FindElement(element.target.c_str());
	if (target < 0)
		return;
	SElementState& scrolled = states[target];
	const SElement& definition = this->definition.elements[target];
	const float maximum = definition.type == EElementType::List ?
		std::max(0.0f, scrolled.items.size() * definition.rowHeight - scrolled.bounds.size.y) : scrolled.scrollLimit;
	const float scroll = state.value * maximum;
	m_layoutDirty |= definition.type != EElementType::List && scroll != scrolled.scroll;
	scrolled.scroll = scroll;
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
	const int index = FindBinding(name);
	if (index < 0 || BindingType(definition.elements[index].type) != value.type)
		return false;
	SElementState& state = states[index];
	const auto& choices = definition.elements[index].choices;
	switch (value.type)
	{
	case EBindingType::Toggle: state.checked = value.toggle; break;
	case EBindingType::Number:
		if (!std::isfinite(value.number))
			return false;
		SetControlValue(index, value.number);
		break;
	case EBindingType::Text:
		if (value.text.size() > MaxTextBytes)
			return false;
		if (!choices.empty())
		{
			const auto choice = std::find_if(choices.begin(), choices.end(),
				[&value](const auto& item) { return item.first == value.text; });
			if (choice == choices.end())
				return false;
			state.selected = static_cast<int>(choice - choices.begin());
		}
		else if (state.text != value.text)
		{
			std::vector<size_t> offsets;
			if (!GetGraphemeBoundaries({ value.text.c_str(), value.text.size() }, offsets))
				return false;
			state.text = value.text;
			state.selection = state.caret = state.text.size();
			state.composition.clear();
			state.caretPositions.clear();
		}
		break;
	}
	return true;
}

bool SCanvas::GetBinding(const char* name, SBindingValue& value) const
{
	const int index = FindBinding(name);
	if (index < 0)
		return false;
	const SElement& item = definition.elements[index];
	const SElementState& state = states[index];
	value.type = BindingType(item.type);
	value.number = state.value;
	value.toggle = state.checked;
	value.text = item.choices.empty() ? state.text : item.choices[state.selected].first;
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
	m_layoutDirty = true;
	UpdateLayout();
	if (m_dropdown >= 0 && !CanFocus(m_dropdown))
		m_dropdown = -1;
	if (!CanFocus(hover))
		hover = -1;
	if (!CanFocus(pressed))
		pressed = -1;
	if (!CanFocus(focus))
		Focus(-1);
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
	m_actions.clear();
	Focus(CanFocus(focusIndex) ? focusIndex : -1);
	if (!m_inputGroup.empty() && focus < 0)
		HandleKey(EKey::Next);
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
}
