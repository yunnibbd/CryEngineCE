#pragma once

#include <CryInput/IInput.h>
#include <CryGameUI/Interface/ICryGameUI.h>

struct IGameFramework;

class CNativeGameUI final
{
public:
	~CNativeGameUI();
	void Update(IGameFramework& framework);
	void Reset();
	bool OnInputEvent(const SInputEvent& event);
	bool OnEscapePressed();

private:
	enum class EMenu { Closed, Pause, Settings, Confirm };

	struct SSettings
	{
		float sensitivity = 30.0f;
		bool invert = false;
		int subtitles = 0;
		string note;

		bool operator==(const SSettings& other) const;
	};

	bool IsMenuOpen() const { return m_menu != EMenu::Closed; }
	void SetMenu(Cry::GameUI::ICryGameUI& ui, IGameFramework& framework, EMenu menu);
	bool UpdateSettings(Cry::GameUI::ICryGameUI& ui);
	void PublishSettings(Cry::GameUI::ICryGameUI& ui);
	SSettings ReadSettings(IGameFramework& framework, bool defaults) const;
	bool SaveSettings(IGameFramework& framework);
	void ApplySettings(const SSettings& settings);

	Cry::GameUI::CanvasId m_canvas = 0;
	bool m_triedLoad = false;
	bool m_ownsPause = false;
	bool m_toggleRequested = false;
	bool m_inGame = false;
	float m_health = -1.0f;
	float m_maxHealth = -1.0f;
	SSettings m_committed;
	SSettings m_draft;
	EMenu m_menu = EMenu::Closed;
};
