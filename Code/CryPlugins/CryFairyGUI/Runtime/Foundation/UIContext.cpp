#include "UIContext.h"

#include "../Controls/GObject.h"
#include "../Controls/GMovieClip.h"
#include "../Controls/GTextField.h"

#include <algorithm>

namespace Cry::FairyGUI
{
CUIContext::CUIContext(FPlatformServices services)
	: m_services(services)
	, m_tweens(*this)
	, m_transitions(*this)
	, m_timers(*this)
	, m_focus(*this)
	, m_asyncLoads(services.pJobs)
	, m_textures(services.pTextureProvider)
{
	if (m_services.pLocalization != nullptr && m_services.pLocalization->GetLanguage() != nullptr)
		m_language = m_services.pLocalization->GetLanguage();
}

void CUIContext::Update(float deltaTime)
{
	if (!m_shuttingDown)
	{
		if (m_services.pLocalization != nullptr)
		{
			const char* const pLanguage = m_services.pLocalization->GetLanguage();
			const std::string language = pLanguage != nullptr ? pLanguage : "";
			if (language != m_language)
			{
				m_language = language;
				RefreshLocalization();
			}
		}
		m_timers.Update(deltaTime);
		m_tweens.Update(deltaTime);
		for (size_t index = 0; index < m_movieClips.size();)
		{
			CGMovieClip* pMovieClip = m_objects.ResolveAs<CGMovieClip>(m_movieClips[index]);
			if (pMovieClip == nullptr)
			{
				m_movieClips.erase(m_movieClips.begin() + index);
				continue;
			}
			pMovieClip->Advance(deltaTime);
			++index;
		}
	}
}

void CUIContext::RefreshLocalization()
{
	if (m_shuttingDown) return;
	m_objects.ForEachLive([](void* pObject)
	{
		if (auto* pTextField = dynamic_cast<CGTextField*>(static_cast<CGObject*>(pObject)))
			pTextField->RefreshLocalization();
	});
}

void CUIContext::RegisterMovieClip(SFairyGuiObjectHandle handle)
{
	if (handle.IsValid() && std::find(m_movieClips.begin(), m_movieClips.end(), handle) == m_movieClips.end())
		m_movieClips.push_back(handle);
}

void CUIContext::UnregisterMovieClip(SFairyGuiObjectHandle handle)
{
	m_movieClips.erase(std::remove(m_movieClips.begin(), m_movieClips.end(), handle), m_movieClips.end());
}

SFairyGuiRuntimeStats CUIContext::GetRuntimeStats() const
{
	SFairyGuiRuntimeStats stats;
	stats.liveObjectCount = static_cast<uint32_t>(m_objects.LiveCount());
	stats.textureCount = static_cast<uint32_t>(m_textures.EntryCount());
	stats.activeTweenCount = static_cast<uint32_t>(m_tweens.ActiveCount());
	stats.activeTransitionCount = static_cast<uint32_t>(m_transitions.ActiveCount());
	stats.activeTimerCount = static_cast<uint32_t>(m_timers.ActiveCount());
	stats.pendingAsyncLoadCount = static_cast<uint32_t>(m_asyncLoads.PendingCount());
	stats.movieClipCount = static_cast<uint32_t>(m_movieClips.size());
	stats.hasFocus = m_focus.FocusedHandle().IsValid();
	stats.shuttingDown = m_shuttingDown;
	size_t listenerCount = 0;
	m_objects.ForEachLive([&listenerCount](void* pObject)
	{
		listenerCount += static_cast<const CGObject*>(pObject)->ListenerCount();
	});
	stats.listenerCount = static_cast<uint32_t>(listenerCount);
	return stats;
}

void CUIContext::SetDesignResolution(uint32_t width, uint32_t height, EFairyGuiScaleMode scaleMode)
{
	m_designWidth = std::max<uint32_t>(width, 1);
	m_designHeight = std::max<uint32_t>(height, 1);
	m_scaleMode = scaleMode;
}

void CUIContext::Shutdown()
{
	if (m_shuttingDown)
	{
		return;
	}
	m_shuttingDown = true;
	m_transitions.Clear();
	m_tweens.Clear();
	m_timers.Clear();
	m_focus.Reset();
	m_asyncLoads.Shutdown();
	m_movieClips.clear();
	m_objects.Clear();
	m_textures.Shutdown();
}
}
