#pragma once

#include "GTextField.h"
#include "../Input/InputTypes.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

namespace Cry::FairyGUI
{
class CGTextInput final : public CGTextField
{
public:
	explicit CGTextInput(CUIContext& context);

	void SetText(const char* text) override;
	const std::string& GetText() const override { return m_value; }
	void SetPrompt(std::string prompt) { m_prompt = std::move(prompt); RefreshDisplay(); }
	const std::string& Prompt() const { return m_prompt; }
	void SetPassword(bool password) { m_password = password; RefreshDisplay(); }
	bool IsPassword() const { return m_password; }
	void SetMaxLength(size_t maximum) { m_maxLength = maximum; NormalizeSelection(); }
	size_t MaxLength() const { return m_maxLength; }
	void SetRestrict(std::string restrict) { m_restrict = std::move(restrict); }
	const std::string& Restrict() const { return m_restrict; }
	void SetKeyboardType(int32_t keyboardType) { m_keyboardType = keyboardType; }
	int32_t KeyboardType() const { return m_keyboardType; }
	void SetEditable(bool editable) { m_editable = editable; }
	bool IsEditable() const { return m_editable; }
	void SetSingleLine(bool singleLine) { m_singleLine = singleLine; }
	bool IsSingleLine() const { return m_singleLine; }

	void SetSelection(size_t start, size_t length = 0);
	size_t SelectionStart() const { return m_selectionStart; }
	size_t SelectionLength() const { return m_selectionLength; }
	size_t CaretPosition() const { return m_selectionStart + m_selectionLength; }
	void HandleIme(const FImeInput& input);
	Format::TResult<void> SetupInput(const Format::FBufferView& data,
		const Format::FPackageData& packageData);

private:
	static void OnKeyDown(SFairyGuiEvent& event, void* pUserData);
	static void OnTextInput(SFairyGuiEvent& event, void* pUserData);
	static void OnFocusChanged(SFairyGuiEvent& event, void* pUserData);
	void HandleKey(EKeyCode key);
	void InsertCodepoint(uint32_t codepoint);
	void ReplaceSelection(const std::string& utf8);
	void DeleteBackward();
	void DeleteForward();
	void MoveCaret(int32_t delta);
	void NormalizeSelection();
	void RefreshDisplay();
	bool AcceptCodepoint(uint32_t codepoint) const;
	static size_t CodepointCount(const std::string& utf8);
	static size_t ByteOffset(const std::string& utf8, size_t codepointIndex);
	static std::string EncodeCodepoint(uint32_t codepoint);

	std::string m_value;
	std::string m_prompt;
	std::string m_restrict;
	std::string m_composition;
	size_t m_compositionSelectionStart = 0;
	size_t m_compositionSelectionLength = 0;
	size_t m_selectionStart = 0;
	size_t m_selectionLength = 0;
	size_t m_maxLength = 0;
	int32_t m_keyboardType = 0;
	bool m_password = false;
	bool m_editable = true;
	bool m_singleLine = false;
};
}
