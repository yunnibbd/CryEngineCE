#include "StdAfx.h"
#include "CryFairyGuiPlugin.h"

#include "CryEnvironment.h"
#include "CryFairyGuiSystem.h"
#include "../Interface/IFairyGuiObject.h"

#include <CryCore/Platform/platform_impl.inl>
#include <CryRenderer/IRenderer.h>
#include <CrySystem/ConsoleRegistration.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/IConsole.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>

namespace Cry::FairyGUI
{
CCryFairyGuiPlugin* CCryFairyGuiPlugin::s_pInstance = nullptr;

CCryFairyGuiPlugin::~CCryFairyGuiPlugin()
{
	EnableUpdate(IEnginePlugin::EUpdateStep::MainUpdate, false);
	EnableUpdate(IEnginePlugin::EUpdateStep::BeforeRender, false);
	EnableUpdate(IEnginePlugin::EUpdateStep::AfterRender, false);
	CloseDemo();
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (pEnv != nullptr && pEnv->pConsole != nullptr)
	{
		pEnv->pConsole->RemoveCommand("fgui_demo_open");
		pEnv->pConsole->RemoveCommand("fgui_demo_close");
		pEnv->pConsole->RemoveCommand("fgui_capture_ppm");
		pEnv->pConsole->RemoveCommand("fgui_stats");
	}
	s_pInstance = nullptr;
	if (m_pSystem != nullptr)
	{
		m_pSystem->Shutdown();
		m_pSystem.reset();
	}
	if (pEnv != nullptr && pEnv->pSystem != nullptr && !pEnv->IsDedicated())
	{
		pEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
	}
}

bool CCryFairyGuiPlugin::Initialize(SSystemGlobalEnvironment& env, const SSystemInitParams& initParams)
{
	(void)initParams;
	if (env.IsDedicated() || env.pSystem == nullptr)
	{
		return true;
	}
	m_pSystem = std::make_unique<CCryFairyGuiSystem>();
	s_pInstance = this;
	env.pSystem->GetISystemEventDispatcher()->RegisterListener(this, "CryFairyGUI");
	if (env.pConsole != nullptr)
	{
		REGISTER_COMMAND("fgui_demo_open", &CCryFairyGuiPlugin::CommandOpenDemo,
			VF_NULL, "fgui_demo_open <package.fui> <component>: load and display a FairyGUI component");
		REGISTER_COMMAND("fgui_demo_close", &CCryFairyGuiPlugin::CommandCloseDemo,
			VF_NULL, "Close the FairyGUI runtime demonstration component");
		REGISTER_COMMAND("fgui_capture_ppm", &CCryFairyGuiPlugin::CommandCapturePpm,
			VF_NULL, "fgui_capture_ppm <output.ppm> [width height]: capture the presented frame as binary PPM");
		REGISTER_COMMAND("fgui_stats", &CCryFairyGuiPlugin::CommandPrintStats,
			VF_NULL, "Print the current FairyGUI runtime lifecycle and render counters");
	}
	CryLogAlways("[FairyGUI] C++ runtime initialized");
	return true;
}

void CCryFairyGuiPlugin::OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam)
{
	(void)wparam;
	(void)lparam;
	if (event == ESYSTEM_EVENT_GAME_POST_INIT_DONE)
	{
		// Native plug-ins are registered with the engine update scheduler only
		// after Initialize() returns. Re-enable every FairyGUI update phase at the
		// post-init boundary so GameLauncher and Sandbox both advance and present
		// the runtime even when the plug-in was loaded during system bootstrap.
		EnableUpdate(IEnginePlugin::EUpdateStep::MainUpdate, true);
		EnableUpdate(IEnginePlugin::EUpdateStep::BeforeRender, true);
		EnableUpdate(IEnginePlugin::EUpdateStep::AfterRender, true);
		CryLogAlways("[FairyGUI] Runtime update and render callbacks enabled");
	}
	else if (event == ESYSTEM_EVENT_FULL_SHUTDOWN || event == ESYSTEM_EVENT_FAST_SHUTDOWN)
	{
		EnableUpdate(IEnginePlugin::EUpdateStep::MainUpdate, false);
		EnableUpdate(IEnginePlugin::EUpdateStep::BeforeRender, false);
		EnableUpdate(IEnginePlugin::EUpdateStep::AfterRender, false);
		CloseDemo();
		if (m_pSystem != nullptr)
		{
			m_pSystem->Shutdown();
		}
	}
}

void CCryFairyGuiPlugin::MainUpdate(float frameTime)
{
	if (m_pSystem != nullptr)
	{
		m_pSystem->Update(frameTime);
	}
}

void CCryFairyGuiPlugin::UpdateBeforeRender()
{
	if (m_pSystem != nullptr)
	{
		m_pSystem->Render();
	}
}

void CCryFairyGuiPlugin::UpdateAfterRender()
{
	if (m_pSystem != nullptr)
	{
		m_pSystem->PostRender();
	}
}

IFairyGuiSystem* CCryFairyGuiPlugin::GetSystem()
{
	return m_pSystem.get();
}

void CCryFairyGuiPlugin::CommandOpenDemo(IConsoleCmdArgs* pArgs)
{
	if (s_pInstance == nullptr || s_pInstance->m_pSystem == nullptr || pArgs == nullptr
		|| pArgs->GetArgCount() != 3)
	{
		CryLogAlways("Usage: fgui_demo_open <package.fui> <component>");
		return;
	}

	s_pInstance->CloseDemo();
	SFairyGuiError error;
	if (!s_pInstance->m_pSystem->LoadPackage(pArgs->GetArg(1),
		s_pInstance->m_demoPackage, &error))
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
			"[FairyGUI] Demo package load failed: %s", error.message);
		return;
	}
	if (!s_pInstance->m_pSystem->CreateObject(s_pInstance->m_demoPackage,
		pArgs->GetArg(2), s_pInstance->m_demoObject, &error))
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
			"[FairyGUI] Demo component creation failed: %s", error.message);
		s_pInstance->m_pSystem->UnloadPackage(s_pInstance->m_demoPackage);
		s_pInstance->m_demoPackage.Reset();
		return;
	}
	CryLogAlways("[FairyGUI] Demo component '%s' loaded from '%s'",
		pArgs->GetArg(2), pArgs->GetArg(1));
}

void CCryFairyGuiPlugin::CommandCloseDemo(IConsoleCmdArgs*)
{
	if (s_pInstance != nullptr)
	{
		s_pInstance->CloseDemo();
	}
}

void CCryFairyGuiPlugin::CommandPrintStats(IConsoleCmdArgs*)
{
	if (s_pInstance == nullptr || s_pInstance->m_pSystem == nullptr)
	{
		CryLogAlways("[FairyGUI] Runtime is not initialized");
		return;
	}
	const SFairyGuiRuntimeStats stats = s_pInstance->m_pSystem->GetRuntimeStats();
	CryLogAlways(
		"[FairyGUI] frame=%llu objects=%u packages=%u textures=%u listeners=%u businessListeners=%u "
		"tweens=%u transitions=%u timers=%u async=%u input=%u pointers=%u captures=%u "
		"movieClips=%u focus=%u drag=%u ime=%u draws=%u vertices=%u indices=%u shuttingDown=%u",
		static_cast<unsigned long long>(stats.frameId), stats.liveObjectCount,
		stats.livePackageCount, stats.textureCount, stats.listenerCount,
		stats.businessEventListenerCount,
		stats.activeTweenCount, stats.activeTransitionCount, stats.activeTimerCount,
		stats.pendingAsyncLoadCount, stats.queuedInputCount, stats.pointerStateCount,
		stats.pointerCaptureCount, stats.movieClipCount, stats.hasFocus ? 1u : 0u,
		stats.dragDropActive ? 1u : 0u, stats.imeCompositionActive ? 1u : 0u,
		stats.drawCallCount, stats.vertexCount,
		stats.indexCount, stats.shuttingDown ? 1u : 0u);
}

namespace
{
bool ParseCaptureDimension(const char* pText, int& value)
{
	if (pText == nullptr || pText[0] == '\0')
	{
		return false;
	}
	errno = 0;
	char* pEnd = nullptr;
	const long parsed = std::strtol(pText, &pEnd, 10);
	if (errno != 0 || pEnd == pText || *pEnd != '\0' || parsed < 1 || parsed > 16384)
	{
		return false;
	}
	value = static_cast<int>(parsed);
	return true;
}
}

void CCryFairyGuiPlugin::CommandCapturePpm(IConsoleCmdArgs* pArgs)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (pArgs == nullptr || (pArgs->GetArgCount() != 2 && pArgs->GetArgCount() != 4)
		|| pEnv == nullptr || pEnv->pRenderer == nullptr || pEnv->pCryPak == nullptr)
	{
		CryLogAlways("Usage: fgui_capture_ppm <output.ppm> [width height]");
		return;
	}

	int width = pEnv->pRenderer->GetWidth();
	int height = pEnv->pRenderer->GetHeight();
	if (pArgs->GetArgCount() == 4
		&& (!ParseCaptureDimension(pArgs->GetArg(2), width)
			|| !ParseCaptureDimension(pArgs->GetArg(3), height)))
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
			"[FairyGUI] Capture dimensions must be integers in the range 1..16384");
		return;
	}

	const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);
	if (pixelCount > std::numeric_limits<size_t>::max() / 3)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
			"[FairyGUI] Capture dimensions overflow the output buffer");
		return;
	}
	const size_t byteCount = pixelCount * 3;
	std::vector<uint32_t> storage((byteCount + sizeof(uint32_t) - 1) / sizeof(uint32_t));
	if (!pEnv->pRenderer->ReadFrameBuffer(storage.data(), width, height, true,
		EReadTextureFormat::RGB8))
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
			"[FairyGUI] Failed to read the presented frame buffer");
		return;
	}

	FILE* const pFile = pEnv->pCryPak->FOpen(pArgs->GetArg(1), "wb");
	if (pFile == nullptr)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
			"[FairyGUI] Failed to open capture output '%s'", pArgs->GetArg(1));
		return;
	}

	char header[64] = {};
	const int headerLength = std::snprintf(header, sizeof(header), "P6\n%d %d\n255\n", width, height);
	const bool headerValid = headerLength > 0 && static_cast<size_t>(headerLength) < sizeof(header);
	const bool headerWritten = headerValid
		&& pEnv->pCryPak->FWrite(header, 1, static_cast<size_t>(headerLength), pFile)
			== static_cast<size_t>(headerLength);
	const bool pixelsWritten = headerWritten
		&& pEnv->pCryPak->FWrite(storage.data(), 1, byteCount, pFile) == byteCount;
	pEnv->pCryPak->FClose(pFile);
	if (!pixelsWritten)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_ERROR,
			"[FairyGUI] Failed while writing capture output '%s'", pArgs->GetArg(1));
		return;
	}

	CryLogAlways("[FairyGUI] Captured %dx%d presented frame to '%s'",
		width, height, pArgs->GetArg(1));
}

void CCryFairyGuiPlugin::CloseDemo()
{
	if (m_pSystem == nullptr)
	{
		m_demoObject.Reset();
		m_demoPackage.Reset();
		return;
	}
	if (m_demoObject.IsValid())
	{
		if (IFairyGuiObject* pObject = m_pSystem->ResolveObject(m_demoObject))
		{
			pObject->Dispose();
		}
		m_demoObject.Reset();
	}
	if (m_demoPackage.IsValid())
	{
		m_pSystem->UnloadPackage(m_demoPackage);
		m_demoPackage.Reset();
	}
}
}

CRYREGISTER_SINGLETON_CLASS(Cry::FairyGUI::CCryFairyGuiPlugin)
