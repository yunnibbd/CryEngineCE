#pragma once

#include "GComponent.h"

namespace Cry::FairyGUI
{
class CGButton final : public CGComponent
{
public:
	explicit CGButton(CUIContext& context) : CGComponent(context, EObjectType::Button)
	{
		SetFocusable(true);
	}
	void SetText(const char* text) override;
	void SetIcon(const char* packageUrl) override;
	void SetSelectedText(const char* text);
	void SetSelectedIcon(const char* packageUrl);
	const std::string& GetText() const override { return m_text; }
	const std::string& GetIcon() const override { return m_icon; }
	void SetSelected(bool selected) override;
	bool IsSelected() const { return m_selected; }
	Format::TResult<void> SetupComponentExtension(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	Format::TResult<void> SetupComponentAfterAdd(const Format::FBufferView& data,
		const Format::FPackageData& packageData) override;
	void HandleControllerChanged(CController& controller) override;

private:
	static void OnClick(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerDown(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerUp(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerEnter(SFairyGuiEvent& event, void* pUserData);
	static void OnPointerLeave(SFairyGuiEvent& event, void* pUserData);
	void SetState(const char* page);
	void SetCurrentState();
	void RefreshContent();

	std::string m_text;
	std::string m_icon;
	std::string m_selectedText;
	std::string m_selectedIcon;
	std::string m_sound;
	std::string m_relatedPageId;
	CGObject* m_pTitleObject = nullptr;
	CGObject* m_pIconObject = nullptr;
	CController* m_pButtonController = nullptr;
	CController* m_pRelatedController = nullptr;
	float m_soundVolume = 1.0f;
	float m_downEffectValue = 0.8f;
	uint8_t m_mode = 0;
	uint8_t m_downEffect = 0;
	bool m_selected = false;
	bool m_over = false;
	bool m_down = false;
	bool m_downScaled = false;
	bool m_listenersInstalled = false;
};
}
