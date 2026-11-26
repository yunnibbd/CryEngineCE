#pragma once

#include "ObjectHandleTable.h"
#include "PlatformServices.h"
#include "../Animation/TweenManager.h"
#include "../Animation/TransitionManager.h"
#include "../Animation/TimerScheduler.h"
#include "../Input/FocusManager.h"
#include "../../Interface/IFairyGuiSystem.h"
#include "../Resources/AsyncLoadQueue.h"
#include "../Resources/TextureCache.h"

#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
class CUIContext
{
public:
	explicit CUIContext(FPlatformServices services);

	bool IsValid() const { return m_services.HasRequiredServices(); }
	bool IsShuttingDown() const { return m_shuttingDown; }
	void SetDesignResolution(uint32_t width, uint32_t height, EFairyGuiScaleMode scaleMode);
	void Update(float deltaTime);
	void RefreshLocalization();
	void Shutdown();
	void RegisterMovieClip(SFairyGuiObjectHandle handle);
	void UnregisterMovieClip(SFairyGuiObjectHandle handle);
	size_t MovieClipCount() const { return m_movieClips.size(); }
	SFairyGuiRuntimeStats GetRuntimeStats() const;

	FPlatformServices& Services() { return m_services; }
	const FPlatformServices& Services() const { return m_services; }
	CObjectHandleTable& Objects() { return m_objects; }
	const CObjectHandleTable& Objects() const { return m_objects; }
	CTweenManager& Tweens() { return m_tweens; }
	const CTweenManager& Tweens() const { return m_tweens; }
	CTransitionManager& Transitions() { return m_transitions; }
	const CTransitionManager& Transitions() const { return m_transitions; }
	CTimerScheduler& Timers() { return m_timers; }
	const CTimerScheduler& Timers() const { return m_timers; }
	CFocusManager& Focus() { return m_focus; }
	const CFocusManager& Focus() const { return m_focus; }
	CAsyncLoadQueue& AsyncLoads() { return m_asyncLoads; }
	const CAsyncLoadQueue& AsyncLoads() const { return m_asyncLoads; }
	CTextureCache& Textures() { return m_textures; }
	const CTextureCache& Textures() const { return m_textures; }

	uint32_t DesignWidth() const { return m_designWidth; }
	uint32_t DesignHeight() const { return m_designHeight; }
	EFairyGuiScaleMode ScaleMode() const { return m_scaleMode; }

private:
	FPlatformServices m_services;
	CObjectHandleTable m_objects;
	CTweenManager m_tweens;
	CTransitionManager m_transitions;
	CTimerScheduler m_timers;
	CFocusManager m_focus;
	CAsyncLoadQueue m_asyncLoads;
	CTextureCache m_textures;
	std::vector<SFairyGuiObjectHandle> m_movieClips;
	std::string m_language;
	uint32_t m_designWidth = 1920;
	uint32_t m_designHeight = 1080;
	EFairyGuiScaleMode m_scaleMode = EFairyGuiScaleMode::MatchWidthOrHeight;
	bool m_shuttingDown = false;
};
}
