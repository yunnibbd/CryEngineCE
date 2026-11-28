#include "StdAfx.h"
#include "Canvas.h"
#include "Text/UnicodeGraphemes.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace Cry::GameUI
{
namespace
{
constexpr size_t MaxListItems = 100000;
constexpr size_t MaxItemFields = 32;
constexpr unsigned int MaxTreeDepth = 64;

bool ReadItem(const SListEntry& entry, SListItemState& item)
{
	if (!entry.key || !entry.text || std::strlen(entry.text) > MaxTextBytes
	    || entry.fieldCount > MaxItemFields || (entry.fieldCount && !entry.fields))
		return false;
	std::vector<size_t> graphemes;
	if (!GetGraphemeBoundaries(entry.text, graphemes))
		return false;
	item.key = entry.key;
	item.text = entry.text;
	item.parentKey = entry.parentKey;
	item.fields.reserve(entry.fieldCount);
	for (size_t i = 0; i < entry.fieldCount; ++i)
	{
		const SListField& field = entry.fields[i];
		if (!field.name || !*field.name || std::strlen(field.name) > 48 || std::strcmp(field.name, "row.text") == 0)
			return false;
		if (std::any_of(item.fields.begin(), item.fields.end(), [&field](const auto& existing) { return existing.first == field.name; }))
			return false;
		switch (field.value.type)
		{
		case EBindingType::Number:
			if (!std::isfinite(field.value.number))
				return false;
			break;
		case EBindingType::Text:
			if (field.value.text.size() > MaxTextBytes || !GetGraphemeBoundaries(field.value.text.c_str(), graphemes))
				return false;
			break;
		case EBindingType::Toggle:
			break;
		default:
			return false;
		}
		const SBindingValue& value = field.value;
		item.fields.emplace_back(field.name, SBindingValue{ value.type, value.text.c_str(), value.number, value.toggle });
	}
	return true;
}

void ProjectTree(SElementState& state)
{
	state.visibleItems.clear();
	std::vector<size_t> pending;
	for (size_t i = state.items.size(); i > 0; --i)
		if (!state.items[i - 1].parentKey)
			pending.push_back(i - 1);
	while (!pending.empty())
	{
		const size_t index = pending.back();
		pending.pop_back();
		const SListItemState& item = state.items[index];
		state.visibleItems.push_back(index);
		if (state.collapsedItems.count(item.key) == 0)
			pending.insert(pending.end(), item.children.rbegin(), item.children.rend());
	}
}

bool ValidateTree(std::vector<SListItemState>& items, const std::unordered_map<uint64, size_t>& indices)
{
	std::vector<size_t> pending;
	for (size_t i = 0; i < items.size(); ++i)
	{
		if (!items[i].parentKey)
		{
			pending.push_back(i);
			continue;
		}
		const auto parent = indices.find(items[i].parentKey);
		if (parent == indices.end())
			return false;
		items[parent->second].children.push_back(i);
	}
	size_t visited = 0;
	while (!pending.empty())
	{
		const size_t index = pending.back();
		pending.pop_back();
		const SListItemState& item = items[index];
		if (item.depth > MaxTreeDepth)
			return false;
		++visited;
		for (const size_t child : item.children)
		{
			items[child].depth = item.depth + 1;
			pending.push_back(child);
		}
	}
	return visited == items.size();
}

const SBindingValue* ListField(const SListItemState& item, const string& field)
{
	const auto value = std::find_if(item.fields.begin(), item.fields.end(),
		[&field](const auto& entry) { return entry.first == field; });
	return value != item.fields.end() ? &value->second : nullptr;
}

bool ContainsFilter(const string& value, const string& filter)
{
	return std::search(value.begin(), value.end(), filter.begin(), filter.end(),
		[](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) != value.end();
}

bool UsesRowProjection(const SElement& element)
{
	return element.listPresentation == EListPresentation::Tree || !element.tableColumns.empty();
}

size_t VisiblePosition(const SElement& element, const SElementState& state, uint64 key)
{
	const size_t count = state.ListCount(element);
	const auto found = state.itemIndices.find(key);
	if (found == state.itemIndices.end())
		return count;
	if (!UsesRowProjection(element))
		return found->second;
	return static_cast<size_t>(std::find(state.visibleItems.begin(), state.visibleItems.end(), found->second) - state.visibleItems.begin());
}

void SelectRange(const SElement& element, SElementState& state, size_t position)
{
	const size_t count = state.ListCount(element);
	if (position >= count)
		return;
	size_t anchor = VisiblePosition(element, state, state.selectionAnchor);
	if (anchor == count)
	{
		anchor = VisiblePosition(element, state, state.selectedRow);
		if (anchor == count)
			anchor = position;
		state.selectionAnchor = state.ListItem(element, anchor).key;
	}
	state.selectedRows.clear();
	for (size_t i = std::min(anchor, position); i <= std::max(anchor, position); ++i)
		state.selectedRows.insert(state.ListItem(element, i).key);
}

void ProjectList(const SElement& element, SElementState& state)
{
	if (element.listPresentation == EListPresentation::Tree)
		ProjectTree(state);
	else if (!element.tableColumns.empty())
	{
		state.visibleItems.clear();
		state.visibleItems.reserve(state.items.size());
		for (size_t i = 0; i < state.items.size(); ++i)
		{
			const SListItemState& item = state.items[i];
			if (state.listFilter.empty() || ContainsFilter(item.text, state.listFilter)
			    || std::any_of(element.tableColumns.begin(), element.tableColumns.end(), [&](const STableColumn& column)
			       { return ContainsFilter(ListCellText(item, column.field), state.listFilter); }))
				state.visibleItems.push_back(i);
		}
		if (state.listSortColumn >= 0)
		{
			const string& field = element.tableColumns[state.listSortColumn].field;
			std::stable_sort(state.visibleItems.begin(), state.visibleItems.end(), [&](size_t a, size_t b)
			{
				if (state.listSortDescending)
					std::swap(a, b);
				const SListItemState& first = state.items[a];
				const SListItemState& second = state.items[b];
				const SBindingValue* left = ListField(first, field);
				const SBindingValue* right = ListField(second, field);
				if (left && right && left->type == EBindingType::Number && right->type == EBindingType::Number)
					return left->number < right->number;
				// Keep a strict ordering when a column has missing or mixed field types.
				const bool leftNumeric = left && left->type == EBindingType::Number;
				const bool rightNumeric = right && right->type == EBindingType::Number;
				if (leftNumeric != rightNumeric)
					return leftNumeric;
				return ListCellText(first, field) < ListCellText(second, field);
			});
		}
	}
	state.listRowOffsets.clear();
	if (element.rowHeightField.empty())
		return;
	const size_t columns = ListColumns(element);
	const size_t count = state.ListCount(element);
	state.listRowOffsets.reserve((count + columns - 1) / columns + 1);
	state.listRowOffsets.push_back(0.0f);
	for (size_t i = 0; i < count; i += columns)
	{
		float height = 0.0f;
		for (size_t j = i; j < std::min(i + columns, count); ++j)
		{
			const SBindingValue* value = ListField(state.ListItem(element, j), element.rowHeightField);
			const float size = value && value->type == EBindingType::Number
				? clamp_tpl(value->number, 6.0f, 8192.0f) : element.rowHeight;
			height = std::max(height, size);
		}
		state.listRowOffsets.push_back(state.listRowOffsets.back() + height);
	}
}
}

size_t ListColumns(const SElement& element)
{
	return element.listPresentation == EListPresentation::Tiles ? element.layout.columns : 1;
}

float ListItemIndent(const SListItemState& item, float width)
{
	return std::min(width * 0.75f, (item.depth + 1) * 20.0f);
}

float TableColumnsWeight(const SElement& element)
{
	float weight = 0.0f;
	for (const STableColumn& column : element.tableColumns)
		weight += column.weight;
	return weight;
}

string ListCellText(const SListItemState& item, const string& name)
{
	if (name == "row.text")
		return item.text;
	const SBindingValue* field = ListField(item, name);
	if (!field)
		return {};
	if (field->type == EBindingType::Number)
		return string().Format("%.7g", field->number);
	if (field->type == EBindingType::Toggle)
		return field->toggle ? "Yes" : "No";
	return field->text;
}

size_t SElementState::ListCount(const SElement& element) const
{
	return UsesRowProjection(element) ? visibleItems.size() : items.size();
}

SListItemState& SElementState::ListItem(const SElement& element, size_t position)
{
	return items[UsesRowProjection(element) ? visibleItems[position] : position];
}

const SListItemState& SElementState::ListItem(const SElement& element, size_t position) const
{
	return items[UsesRowProjection(element) ? visibleItems[position] : position];
}

float SElementState::ListScrollLimit(const SElement& element) const
{
	const size_t columns = ListColumns(element);
	const size_t rows = (ListCount(element) + columns - 1) / columns;
	const float header = element.tableColumns.empty() ? 0.0f : element.rowHeight;
	return std::max(0.0f, ListRowStart(element, rows) - std::max(0.0f, bounds.size.y - header));
}

float SElementState::ListRowStart(const SElement& element, size_t row) const
{
	return listRowOffsets.empty() ? row * element.rowHeight : listRowOffsets[std::min(row, listRowOffsets.size() - 1)];
}

float SElementState::ListRowHeight(const SElement& element, size_t row) const
{
	return ListRowStart(element, row + 1) - ListRowStart(element, row);
}

size_t SElementState::ListRowAt(const SElement& element, float y) const
{
	y = std::max(0.0f, y);
	return listRowOffsets.empty() ? static_cast<size_t>(y / element.rowHeight)
		: static_cast<size_t>(std::upper_bound(listRowOffsets.begin(), listRowOffsets.end(), y) - listRowOffsets.begin() - 1);
}

bool SCanvas::SetListEntries(int index, const SListEntry* entries, size_t count)
{
	if (index < 0 || count > MaxListItems || (count && !entries))
		return false;
	const SElement& element = definition.elements[index];
	if (element.type != EElementType::List)
		return false;
	std::vector<SListItemState> items;
	std::unordered_map<uint64, size_t> indices;
	items.reserve(count);
	indices.reserve(count);
	const bool tree = element.listPresentation == EListPresentation::Tree;
	for (size_t i = 0; i < count; ++i)
	{
		SListItemState item;
		if (!ReadItem(entries[i], item) || (!tree && item.parentKey) || !indices.emplace(item.key, i).second)
			return false;
		items.push_back(std::move(item));
	}
	if (tree && !ValidateTree(items, indices))
		return false;

	SElementState& state = states[index];
	const size_t columns = ListColumns(element);
	const size_t top = state.ListRowAt(element, state.scroll);
	const float rowOffset = state.scroll - state.ListRowStart(element, top);
	const size_t first = top * columns;
	const uint64 topKey = first < state.ListCount(element) ? state.ListItem(element, first).key : 0;
	state.items = std::move(items);
	state.itemIndices = std::move(indices);
	for (auto i = state.collapsedItems.begin(); i != state.collapsedItems.end();)
	{
		if (state.itemIndices.count(*i) == 0)
			i = state.collapsedItems.erase(i);
		else
			++i;
	}
	ProjectList(element, state);
	if (state.itemIndices.count(state.selectedRow) == 0)
		state.selectedRow = state.ListCount(element) && element.selectFirst ? state.ListItem(element, 0).key : 0;
	if (!state.itemIndices.count(state.selectionAnchor))
		state.selectionAnchor = state.selectedRow;
	for (auto it = state.selectedRows.begin(); it != state.selectedRows.end();)
	{
		if (state.itemIndices.count(*it) == 0)
			it = state.selectedRows.erase(it);
		else
			++it;
	}
	if (element.multiSelect && element.selectFirst && state.selectedRows.empty() && state.selectedRow)
		state.selectedRows.insert(state.selectedRow);
	if (state.itemIndices.count(state.listPress.key) == 0)
		state.listPress = {};
	for (size_t i = 0; topKey && i < state.ListCount(element); ++i)
	{
		if (state.ListItem(element, i).key == topKey)
		{
			const size_t row = i / columns;
			state.scroll = state.ListRowStart(element, row) + std::min(rowOffset, state.ListRowHeight(element, row));
			break;
		}
	}
	state.scroll = std::min(state.scroll, state.ListScrollLimit(element));
	InvalidatePaint();
	return true;
}

bool SCanvas::UpdateListEntry(int index, const SListEntry& entry)
{
	if (index < 0 || definition.elements[index].type != EElementType::List)
		return false;
	SElementState& state = states[index];
	const auto found = state.itemIndices.find(entry.key);
	if (found == state.itemIndices.end())
		return false;
	SListItemState updated;
	SListItemState& current = state.items[found->second];
	if (entry.parentKey != current.parentKey || !ReadItem(entry, updated))
		return false;
	current.text = std::move(updated.text);
	current.fields = std::move(updated.fields);
	const SElement& element = definition.elements[index];
	if (!element.tableColumns.empty() || !element.rowHeightField.empty())
	{
		ProjectList(element, state);
		state.scroll = std::min(state.scroll, state.ListScrollLimit(element));
	}
	InvalidatePaint();
	return true;
}

bool SCanvas::SetTreeItemExpanded(int index, uint64 key, bool expanded)
{
	if (index < 0 || definition.elements[index].listPresentation != EListPresentation::Tree)
		return false;
	SElementState& state = states[index];
	const auto item = state.itemIndices.find(key);
	if (item == state.itemIndices.end() || state.items[item->second].children.empty())
		return false;
	const size_t changed = expanded ? state.collapsedItems.erase(key) : state.collapsedItems.insert(key).second;
	if (changed)
	{
		const SElement& element = definition.elements[index];
		ProjectList(element, state);
		state.scroll = std::min(state.scroll, state.ListScrollLimit(element));
		InvalidatePaint();
	}
	return true;
}

bool SCanvas::SetListFilter(int index, const char* filter)
{
	if (index < 0 || !filter || std::strlen(filter) > MaxTextBytes)
		return false;
	const SElement& element = definition.elements[index];
	if (element.tableColumns.empty())
		return false;
	SElementState& state = states[index];
	if (state.listFilter != filter)
	{
		state.listFilter = filter;
		state.scroll = 0.0f;
		state.listPress = {};
		ProjectList(element, state);
		InvalidatePaint();
	}
	return true;
}

SListHit SCanvas::HitListItem(int index, const Vec2& position)
{
	SElementState& state = states[index];
	const SElement& element = definition.elements[index];
	const Vec2 local = state.geometryTransform.Unmap(ToLayoutPosition(position)) - state.visualBounds.position;
	if (local.x < 0 || local.y < 0 || state.visualBounds.size.x <= 0 || state.transformScale <= 0)
		return {};
	const size_t columns = ListColumns(element);
	const float width = state.visualBounds.size.x / columns;
	const float header = element.tableColumns.empty() ? 0.0f : element.rowHeight;
	int tableColumn = -1;
	float cellLeft = 0.0f;
	float cellWidth = width;
	if (!element.tableColumns.empty())
	{
		const float unit = state.visualBounds.size.x / TableColumnsWeight(element);
		for (size_t i = 0; i < element.tableColumns.size(); ++i)
		{
			cellWidth = element.tableColumns[i].weight * unit;
			if (local.x < cellLeft + cellWidth)
			{
				tableColumn = static_cast<int>(i);
				break;
			}
			cellLeft += cellWidth;
		}
		if (local.y < header * state.transformScale)
			return { 0, -1, false, tableColumn };
	}
	const float y = local.y / state.transformScale - header + state.scroll;
	const size_t rowIndex = state.ListRowAt(element, y);
	const size_t column = std::min(columns - 1, static_cast<size_t>(local.x / width));
	const size_t indexInList = rowIndex * columns + column;
	if (indexInList >= state.ListCount(element))
		return {};
	const SListItemState& item = state.ListItem(element, indexInList);
	const float indent = element.listPresentation == EListPresentation::Tree ? ListItemIndent(item, width) : 0.0f;
	const float x = local.x - column * width - cellLeft;
	if (!item.children.empty() && x >= indent - 20.0f && x < indent)
		return { item.key, -1, true };
	int control = -1;
	if (SCanvas* row = state.ListTemplate(tableColumn); row && x >= indent && cellWidth > indent)
	{
		const float height = state.ListRowHeight(element, rowIndex);
		row->SetClientSize(Vec2(cellWidth - indent, height * state.transformScale));
		row->UpdateLayout();
		control = row->HitTest(Vec2((x - indent) / (cellWidth - indent), (y - state.ListRowStart(element, rowIndex)) / height), false);
	}
	return { item.key, control, false, control >= 0 ? tableColumn : -1 };
}

const SElement* SCanvas::ActivateListItem(int index, const SListHit& hit, bool extendSelection)
{
	const SElement& element = definition.elements[index];
	SElementState& state = states[index];
	if (!hit.key && hit.tableColumn >= 0)
	{
		state.listSortDescending = state.listSortColumn == hit.tableColumn && !state.listSortDescending;
		state.listSortColumn = hit.tableColumn;
		state.scroll = 0.0f;
		ProjectList(element, state);
		InvalidatePaint();
		return nullptr;
	}
	if (!hit.key)
		return nullptr;
	if (element.multiSelect && !hit.expander && hit.control < 0)
	{
		if (extendSelection)
			SelectRange(element, state, VisiblePosition(element, state, hit.key));
		else
		{
			state.selectionAnchor = hit.key;
			if (!state.selectedRows.erase(hit.key))
				state.selectedRows.insert(hit.key);
		}
	}
	state.selectedRow = hit.key;
	state.listFocusControl = hit.control;
	state.listFocusColumn = hit.tableColumn;
	InvalidatePaint();
	if (hit.expander)
	{
		SetTreeItemExpanded(index, hit.key, state.collapsedItems.count(hit.key) != 0);
		return &element;
	}
	if (SCanvas* content = state.ListTemplate(hit.tableColumn); hit.control >= 0 && content)
	{
		const auto found = state.itemIndices.find(hit.key);
		if (found == state.itemIndices.end())
			return nullptr;
		const SElement& child = content->definition.elements[hit.control];
		SBindingValue value;
		if (child.type == EElementType::ToggleButton)
		{
			auto& fields = state.items[found->second].fields;
			const string& binding = hit.tableColumn >= 0 && child.binding == "cell.value" ? element.tableColumns[hit.tableColumn].field : child.binding;
			const auto bound = std::find_if(fields.begin(), fields.end(),
				[&binding](const auto& field) { return field.first == binding; });
			const bool checked = bound != fields.end() && bound->second.type == EBindingType::Toggle
				? bound->second.toggle : child.startsChecked;
			value = SBindingValue::Toggle(!checked);
			if (bound != fields.end())
			{
				if (bound->second.type != EBindingType::Toggle)
					return nullptr;
				bound->second = value;
			}
			else if (!binding.empty())
			{
				if (fields.size() >= MaxItemFields)
					return nullptr;
				fields.emplace_back(binding, value);
			}
			if (!element.tableColumns.empty() && (!state.listFilter.empty() ||
			    (state.listSortColumn >= 0 && element.tableColumns[state.listSortColumn].field == binding)))
				ProjectList(element, state);
		}
		QueueListAction(element, child.action.c_str(), hit.key, 0, value, hit.tableColumn);
		return &element;
	}
	QueueListAction(element, element.action.c_str(), hit.key, 0, {});
	return &element;
}

bool SCanvas::NavigateList(int index, EKey key, bool extendSelection)
{
	if (key != EKey::Activate && key != EKey::Up && key != EKey::Down && key != EKey::Home
	    && key != EKey::End && key != EKey::Left && key != EKey::Right)
		return false;
	const SElement& element = definition.elements[index];
	SElementState& state = states[index];
	const size_t count = state.ListCount(element);
	if (!count)
		return false;
	size_t selected = VisiblePosition(element, state, state.selectedRow);
	const size_t columns = ListColumns(element);
	if (key == EKey::Activate)
	{
		const uint64 rowKey = state.ListItem(element, selected < count ? selected : 0).key;
		return ActivateListItem(index, { rowKey, state.listFocusControl, false, state.listFocusColumn }, extendSelection) != nullptr;
	}
	if ((key == EKey::Left || key == EKey::Right) && selected < count)
	{
		const SListItemState& item = state.ListItem(element, selected);
		if (element.listPresentation == EListPresentation::Tree)
		{
			const bool right = key == EKey::Right;
			const bool collapsed = state.collapsedItems.count(item.key) != 0;
			if (!item.children.empty() && collapsed == right)
				return SetTreeItemExpanded(index, item.key, right);
			if (right && item.children.empty())
				return true;
			if (!right && !item.parentKey)
				return true;
			if (!right)
				while (selected > 0 && state.ListItem(element, selected - 1).key != item.parentKey)
					--selected;
			key = right ? EKey::Down : EKey::Up;
		}
		else if ((state.row || !state.cells.empty()) && columns == 1)
		{
			const int direction = key == EKey::Right ? 1 : -1;
			const int first = state.row ? -1 : 0;
			const int last = state.row ? -1 : static_cast<int>(state.cells.size()) - 1;
			int column = state.listFocusControl >= 0 ? state.listFocusColumn : (direction > 0 ? first : last);
			const int previous = state.listFocusControl;
			const int previousColumn = state.listFocusColumn;
			state.listFocusControl = state.listFocusColumn = -1;
			for (; column >= first && column <= last && state.listFocusControl < 0; column += direction)
			{
				SCanvas* row = state.ListTemplate(column);
				if (!row)
					continue;
				row->UpdateLayout();
				const int count = static_cast<int>(row->states.size());
				int child = column == previousColumn && previous >= 0 ? previous + direction : (direction > 0 ? 0 : count - 1);
				for (; child >= 0 && child < count; child += direction)
					if (row->CanFocus(child))
					{
						state.listFocusControl = child;
						state.listFocusColumn = column;
						break;
					}
			}
			InvalidatePaint();
			return true;
		}
	}
	size_t position = selected < count ? selected : 0;
	switch (key)
	{
	case EKey::Home: position = 0; break;
	case EKey::End: position = count - 1; break;
	case EKey::Up: position = position >= columns ? position - columns : 0; break;
	case EKey::Down: if (selected < count) position = std::min(count - 1, position + columns); break;
	case EKey::Left: if (columns <= 1) return false; if (position) --position; break;
	case EKey::Right: if (columns <= 1) return false; position = std::min(count - 1, position + 1); break;
	default: return false;
	}
	const size_t row = position / columns;
	const float top = state.ListRowStart(element, row);
	const float header = element.tableColumns.empty() ? 0.0f : element.rowHeight;
	const float bottom = std::min(top, std::max(0.0f, top + state.ListRowHeight(element, row) - state.bounds.size.y + header));
	state.scroll = clamp_tpl(state.scroll, bottom, top);
	if (element.multiSelect)
	{
		if (extendSelection)
		{
			SelectRange(element, state, position);
			QueueListAction(element, element.action.c_str(), state.ListItem(element, position).key, 0, {});
		}
		else
			state.selectionAnchor = state.ListItem(element, position).key;
		state.selectedRow = state.ListItem(element, position).key;
		state.listFocusControl = state.listFocusColumn = -1;
		InvalidatePaint();
		return true;
	}
	return ActivateListItem(index, { state.ListItem(element, position).key, -1, false }) != nullptr;
}

void SCanvas::QueueListAction(const SElement& element, const char* action, uint64 key, uint64 targetKey, const SBindingValue& value, int column)
{
	QueueAction(action);
	if (action && *action && m_listActions.size() < 64)
		m_listActions.push_back({ { element.id, action, key, targetKey, value }, column >= 0 ? element.tableColumns[column].field.c_str() : "" });
}

bool SCanvas::PopListAction(SListAction& action, string* columnField)
{
	if (m_listActions.empty())
		return false;
	action = std::move(m_listActions.front().action);
	if (columnField)
		*columnField = std::move(m_listActions.front().column);
	m_listActions.pop_front();
	return true;
}
}
