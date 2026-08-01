#include "GTextInput.h"

#include "../../Format/ByteBuffer.h"

#include <algorithm>

namespace Cry::FairyGUI
{
CGTextInput::CGTextInput(CUIContext& context)
	: CGTextField(context, EObjectType::InputText)
{
	SetFocusable(true);
	AddEventListener(EFairyGuiEventId::KeyDown, &OnKeyDown, this);
	AddEventListener(EFairyGuiEventId::TextInput, &OnTextInput, this);
	AddEventListener(EFairyGuiEventId::FocusIn, &OnFocusChanged, this);
	AddEventListener(EFairyGuiEventId::FocusOut, &OnFocusChanged, this);
}

size_t CGTextInput::CodepointCount(const std::string& utf8)
{
	size_t count = 0;
	for (unsigned char value : utf8) if ((value & 0xc0u) != 0x80u) ++count;
	return count;
}

size_t CGTextInput::ByteOffset(const std::string& utf8, size_t codepointIndex)
{
	size_t current = 0;
	for (size_t offset = 0; offset < utf8.size(); ++offset)
	{
		if ((static_cast<unsigned char>(utf8[offset]) & 0xc0u) != 0x80u)
		{
			if (current == codepointIndex) return offset;
			++current;
		}
	}
	return utf8.size();
}

std::string CGTextInput::EncodeCodepoint(uint32_t codepoint)
{
	std::string result;
	if (codepoint <= 0x7fu) result.push_back(static_cast<char>(codepoint));
	else if (codepoint <= 0x7ffu)
	{
		result.push_back(static_cast<char>(0xc0u | (codepoint >> 6)));
		result.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
	}
	else if (codepoint <= 0xffffu && (codepoint < 0xd800u || codepoint > 0xdfffu))
	{
		result.push_back(static_cast<char>(0xe0u | (codepoint >> 12)));
		result.push_back(static_cast<char>(0x80u | ((codepoint >> 6) & 0x3fu)));
		result.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
	}
	else if (codepoint <= 0x10ffffu)
	{
		result.push_back(static_cast<char>(0xf0u | (codepoint >> 18)));
		result.push_back(static_cast<char>(0x80u | ((codepoint >> 12) & 0x3fu)));
		result.push_back(static_cast<char>(0x80u | ((codepoint >> 6) & 0x3fu)));
		result.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
	}
	return result;
}

void CGTextInput::NormalizeSelection()
{
	const size_t length = CodepointCount(m_value);
	m_selectionStart = std::min(m_selectionStart, length);
	m_selectionLength = std::min(m_selectionLength, length - m_selectionStart);
}

void CGTextInput::SetText(const char* text)
{
	m_value = text != nullptr ? text : "";
	if (m_maxLength != 0 && CodepointCount(m_value) > m_maxLength)
		m_value.erase(ByteOffset(m_value, m_maxLength));
	m_selectionStart = CodepointCount(m_value);
	m_selectionLength = 0;
	m_composition.clear();
	m_compositionSelectionStart = 0;
	m_compositionSelectionLength = 0;
	RefreshDisplay();
}

void CGTextInput::SetSelection(size_t start, size_t length)
{
	m_selectionStart = start;
	m_selectionLength = length;
	NormalizeSelection();
	RefreshDisplay();
}

bool CGTextInput::AcceptCodepoint(uint32_t codepoint) const
{
	if (codepoint == 0 || codepoint > 0x10ffffu || (codepoint >= 0xd800u && codepoint <= 0xdfffu)) return false;
	if (m_singleLine && (codepoint == '\n' || codepoint == '\r')) return false;
	if (m_restrict.empty()) return true;
	const std::string encoded = EncodeCodepoint(codepoint);
	return !encoded.empty() && m_restrict.find(encoded) != std::string::npos;
}

void CGTextInput::ReplaceSelection(const std::string& utf8)
{
	if (!m_editable) return;
	const size_t begin = ByteOffset(m_value, m_selectionStart);
	const size_t end = ByteOffset(m_value, m_selectionStart + m_selectionLength);
	std::string insertion = utf8;
	if (m_maxLength != 0)
	{
		const size_t retained = CodepointCount(m_value) - m_selectionLength;
		const size_t allowed = retained < m_maxLength ? m_maxLength - retained : 0;
		if (CodepointCount(insertion) > allowed) insertion.erase(ByteOffset(insertion, allowed));
	}
	m_value.replace(begin, end - begin, insertion);
	m_selectionStart += CodepointCount(insertion);
	m_selectionLength = 0;
	m_composition.clear();
	m_compositionSelectionStart = 0;
	m_compositionSelectionLength = 0;
	RefreshDisplay();
	DispatchEvent(EFairyGuiEventId::Changed);
}

void CGTextInput::InsertCodepoint(uint32_t codepoint)
{
	if (!AcceptCodepoint(codepoint)) return;
	ReplaceSelection(EncodeCodepoint(codepoint));
}

void CGTextInput::DeleteBackward()
{
	if (m_selectionLength == 0 && m_selectionStart > 0)
	{
		--m_selectionStart;
		m_selectionLength = 1;
	}
	if (m_selectionLength != 0) ReplaceSelection({});
}

void CGTextInput::DeleteForward()
{
	if (m_selectionLength == 0 && m_selectionStart < CodepointCount(m_value)) m_selectionLength = 1;
	if (m_selectionLength != 0) ReplaceSelection({});
}

void CGTextInput::MoveCaret(int32_t delta)
{
	const int64_t caret = static_cast<int64_t>(m_selectionStart + m_selectionLength) + delta;
	m_selectionStart = static_cast<size_t>(std::max<int64_t>(0,
		std::min<int64_t>(static_cast<int64_t>(CodepointCount(m_value)), caret)));
	m_selectionLength = 0;
	RefreshDisplay();
}

void CGTextInput::HandleKey(EKeyCode key)
{
	if (!m_editable) return;
	switch (key)
	{
	case EKeyCode::Backspace: DeleteBackward(); break;
	case EKeyCode::DeleteKey: DeleteForward(); break;
	case EKeyCode::Left: MoveCaret(-1); break;
	case EKeyCode::Right: MoveCaret(1); break;
	case EKeyCode::Home: SetSelection(0); break;
	case EKeyCode::End: SetSelection(CodepointCount(m_value)); break;
	case EKeyCode::Enter:
		if (m_singleLine) DispatchEvent(EFairyGuiEventId::Submit);
		else InsertCodepoint('\n');
		break;
	default: break;
	}
}

void CGTextInput::RefreshDisplay()
{
	std::string display = m_value;
	if (!m_composition.empty())
		display.insert(ByteOffset(display, m_selectionStart), m_composition);
	if (display.empty() && !m_prompt.empty() && Context().Focus().FocusedObject() != this)
		display = m_prompt;
	else if (m_password && !display.empty())
	{
		const size_t length = CodepointCount(display);
		display.clear();
		for (size_t index = 0; index < length; ++index) display += "\xe2\x80\xa2";
	}
	CGTextField::SetText(display.c_str());
	const bool hasComposition = !m_composition.empty();
	TextNode()->SetEditingState(Context().Focus().FocusedObject() == this && m_editable,
		hasComposition ? m_selectionStart + m_compositionSelectionStart : m_selectionStart,
		hasComposition ? m_compositionSelectionLength : m_selectionLength);
}

void CGTextInput::OnKeyDown(SFairyGuiEvent& event, void* pUserData)
{
	static_cast<CGTextInput*>(pUserData)->HandleKey(static_cast<EKeyCode>(event.keyCode));
}

void CGTextInput::OnTextInput(SFairyGuiEvent& event, void* pUserData)
{
	static_cast<CGTextInput*>(pUserData)->InsertCodepoint(event.codepoint);
}

void CGTextInput::OnFocusChanged(SFairyGuiEvent&, void* pUserData)
{
	static_cast<CGTextInput*>(pUserData)->RefreshDisplay();
}

void CGTextInput::HandleIme(const FImeInput& input)
{
	SFairyGuiEvent event;
	switch (input.type)
	{
	case FImeInput::EType::Start:
		m_composition.clear();
		m_compositionSelectionStart = 0;
		m_compositionSelectionLength = 0;
		event.id = EFairyGuiEventId::ImeStart; RefreshDisplay(); break;
	case FImeInput::EType::Update:
		m_composition = input.text;
		m_compositionSelectionStart = std::min(input.selectionStart, CodepointCount(m_composition));
		m_compositionSelectionLength = std::min(input.selectionLength,
			CodepointCount(m_composition) - m_compositionSelectionStart);
		event.id = EFairyGuiEventId::ImeUpdate; RefreshDisplay(); break;
	case FImeInput::EType::Commit:
		m_compositionSelectionStart = 0;
		m_compositionSelectionLength = 0;
		event.id = EFairyGuiEventId::ImeCommit; ReplaceSelection(input.text); break;
	case FImeInput::EType::Cancel:
		m_composition.clear();
		m_compositionSelectionStart = 0;
		m_compositionSelectionLength = 0;
		event.id = EFairyGuiEventId::ImeCancel; RefreshDisplay(); break;
	}
	DispatchEvent(event);
}

Format::TResult<void> CGTextInput::SetupInput(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 4);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto prompt = buffer.ReadStringRef();
	auto restrict = buffer.ReadStringRef();
	auto maxLength = buffer.ReadI32();
	auto keyboardType = buffer.ReadI32();
	auto password = buffer.ReadBool();
	if (!prompt || !restrict || !maxLength || !keyboardType || !password || maxLength.Value() < 0)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "text input setup is invalid"));
	m_prompt = prompt.TakeValue();
	m_restrict = restrict.TakeValue();
	m_maxLength = static_cast<size_t>(maxLength.Value());
	m_keyboardType = keyboardType.Value();
	m_password = password.Value();
	RefreshDisplay();
	return Format::TResult<void>::Success();
}
}
