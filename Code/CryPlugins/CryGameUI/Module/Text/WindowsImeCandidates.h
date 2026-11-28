#pragma once

#include "Canvas/Canvas.h"

#include <CryString/UnicodeIterator.h>
#include <algorithm>
#include <cwchar>
#include <imm.h>

namespace Cry::GameUI
{
class CWindowsImeCandidates
{
public:
	SCanvas* Update(HWND window, const Vec2& caret, const Vec2& caretSize, const Vec2& client)
	{
		std::vector<string> candidates;
		int selected = -1;
		if (window)
		{
			if (HIMC context = ImmGetContext(window))
			{
				ReadPage(context, candidates, selected);
				ImmReleaseContext(window, context);
			}
		}
		if (candidates.empty() || client.x < 48 || client.y < 48)
		{
			Clear();
			return nullptr;
		}
		const float width = std::min(280.0f, client.x);
		const float rowHeight = std::min(33.0f, client.y / static_cast<float>(candidates.size()));
		const float height = rowHeight * candidates.size();
		const float below = caret.y + caretSize.y + 4.0f;
		const Vec2 position(clamp_tpl(caret.x, 0.0f, client.x - width),
			clamp_tpl(below + height <= client.y ? below : caret.y - height - 4.0f, 0.0f, client.y - height));
		if (m_canvas && candidates == m_candidates && m_selected == selected && m_position == position && m_client == client)
			return m_canvas.get();

		auto definition = std::make_shared<SCanvasDefinition>();
		definition->version = 2;
		definition->size = client;
		definition->scaleMode = EScaleMode::Pixel;
		definition->backdrop = 0;
		SElement root;
		root.position = position;
		root.size = Vec2(width, height);
		root.color = 0xff172532u;
		root.layout.clip = true;
		root.hitTest = ENodeHitTest::None;
		root.subtreeEnd = 1 + static_cast<int>(candidates.size());
		definition->elements.push_back(root);
		for (size_t i = 0; i < candidates.size(); ++i)
		{
			SElement row;
			row.parent = 0;
			row.subtreeEnd = 2 + static_cast<int>(i);
			row.type = EElementType::Button;
			row.disabled = false;
			row.focusStroke = false;
			row.position = Vec2(3.0f, rowHeight * i);
			row.size = Vec2(width - 6.0f, rowHeight);
			row.textAlignment = ETextAlignment::Left;
			row.fontSize = std::min(22.0f, rowHeight * 0.67f);
			row.color = selected == static_cast<int>(i) ? 0xff315e75u : 0xff172532u;
			row.textColor = 0xffe9f4fbu;
			row.text.Format("%zu.  %s", i + 1, candidates[i].c_str());
			definition->elements.push_back(std::move(row));
		}
		m_candidates = std::move(candidates);
		m_selected = selected;
		m_position = position;
		m_client = client;
		m_canvas = std::make_unique<SCanvas>(std::move(definition));
		return m_canvas.get();
	}

	void Clear()
	{
		m_canvas.reset();
		m_candidates.clear();
	}

private:
	static void ReadPage(HIMC context, std::vector<string>& candidates, int& selected)
	{
		constexpr size_t offsets = offsetof(CANDIDATELIST, dwOffset);
		const DWORD bytes = ImmGetCandidateListW(context, 0, nullptr, 0);
		if (bytes < sizeof(CANDIDATELIST) || bytes > 65536)
			return;
		std::vector<DWORD> data((bytes + sizeof(DWORD) - 1) / sizeof(DWORD));
		auto* list = reinterpret_cast<CANDIDATELIST*>(data.data());
		if (ImmGetCandidateListW(context, 0, list, bytes) != bytes || list->dwSize > bytes
		    || list->dwSize < sizeof(CANDIDATELIST) || list->dwCount > (list->dwSize - offsets) / sizeof(DWORD)
		    || list->dwPageStart >= list->dwCount)
			return;
		const auto* payload = reinterpret_cast<const char*>(list);
		const DWORD first = list->dwPageStart;
		const DWORD count = std::min({ list->dwCount - first, list->dwPageSize ? list->dwPageSize : 9, DWORD(9) });
		const size_t headerSize = offsets + list->dwCount * sizeof(DWORD);
		for (DWORD page = 0; page < count; ++page)
		{
			const DWORD index = first + page;
			const DWORD offset = list->dwOffset[index];
			if (offset < headerSize || offset >= list->dwSize || offset % alignof(wchar_t))
				return;
			const auto* start = reinterpret_cast<const wchar_t*>(payload + offset);
			const auto* end = std::wmemchr(start, L'\0', (list->dwSize - offset) / sizeof(wchar_t));
			if (!end || end - start > 256)
				return;
			string label;
			Unicode::Convert(label, std::wstring(start, end));
			candidates.push_back(std::move(label));
			if (index == list->dwSelection)
				selected = static_cast<int>(page);
		}
	}

	std::unique_ptr<SCanvas> m_canvas;
	std::vector<string> m_candidates;
	int m_selected = -1;
	Vec2 m_position = Vec2(ZERO);
	Vec2 m_client = Vec2(ZERO);
};
}
