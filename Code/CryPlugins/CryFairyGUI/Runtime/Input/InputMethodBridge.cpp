#include "InputMethodBridge.h"

#include "../Text/Utf8.h"

#include <algorithm>

namespace Cry::FairyGUI
{
namespace
{
size_t CountCodepoints(const std::string& text)
{
	size_t count = 0;
	for (size_t offset = 0; offset < text.size(); ++count)
	{
		CUtf8::DecodeNext(text, offset);
	}
	return count;
}
}

void CInputMethodBridge::Deliver(const FImeInput& input) const
{
	if (m_consumer) m_consumer(input);
}

bool CInputMethodBridge::Submit(FImeInput input)
{
	if (!CUtf8::IsValid(input.text)) return false;
	const size_t codepointCount = CountCodepoints(input.text);
	input.selectionStart = std::min(input.selectionStart, codepointCount);
	input.selectionLength = std::min(input.selectionLength,
		codepointCount - input.selectionStart);

	switch (input.type)
	{
	case FImeInput::EType::Start:
		m_composing = true;
		input.text.clear();
		input.selectionStart = 0;
		input.selectionLength = 0;
		Deliver(input);
		return true;
	case FImeInput::EType::Update:
		if (!m_composing)
		{
			FImeInput start;
			start.type = FImeInput::EType::Start;
			Deliver(start);
			m_composing = true;
		}
		Deliver(input);
		return true;
	case FImeInput::EType::Commit:
		Deliver(input);
		m_composing = false;
		return true;
	case FImeInput::EType::Cancel:
		if (!m_composing) return true;
		input.text.clear();
		input.selectionStart = 0;
		input.selectionLength = 0;
		Deliver(input);
		m_composing = false;
		return true;
	}
	return false;
}

void CInputMethodBridge::CancelComposition()
{
	FImeInput input;
	input.type = FImeInput::EType::Cancel;
	Submit(std::move(input));
}
}
