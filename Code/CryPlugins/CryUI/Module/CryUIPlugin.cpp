#include "StdAfx.h"
#include "CryUIPlugin.h"

#include <CrySchematyc/Env/IEnvRegistry.h>
#include <CrySchematyc/Env/EnvPackage.h>
#include <CrySchematyc/Utils/SharedString.h>
#include <CrySchematyc/CoreAPI.h>

#include <CryCore/Platform/platform_impl.inl>
#include <CrySystem/ConsoleRegistration.h>

#include <CryInput/IHardwareMouse.h>


CPlugin_CryUI::~CPlugin_CryUI()
{
	if (gEnv->pSystem != nullptr && !gEnv->IsDedicated())
	{
		gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
	}

#ifndef CRY_IS_MONOLITHIC_BUILD 
	if (gEnv->pSchematyc != nullptr && !gEnv->IsDedicated())
	{
		gEnv->pSchematyc->GetEnvRegistry().DeregisterPackage(CPlugin_CryUI::GetCID());
	}
#endif
}

bool CPlugin_CryUI::Initialize(SSystemGlobalEnvironment& env, const SSystemInitParams& initParams)
{
	CryLogAlways("[CryUI] Plugin Initialize");

	if (gEnv->pSystem != nullptr && !gEnv->IsDedicated())
	{
		gEnv->pSystem->GetISystemEventDispatcher()->RegisterListener(this, "CCryUI_Listener");
	}

	if (!gEnv->IsDedicated())
	{
		m_pUISystem = std::make_unique<CryUI::CCryUISystem>();
	}

	return true;
}

void CPlugin_CryUI::OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam)
{
	if (gEnv->IsDedicated())
	{
		return;
	}

	switch (event)
	{
	case ESYSTEM_EVENT_GAME_POST_INIT_DONE:
	{
		CryLogAlways("[CryUI] GAME_POST_INIT_DONE");

		if (m_pUISystem && gEnv->pRenderer)
		{
			const int width = gEnv->pRenderer->GetOverlayWidth();
			const int height = gEnv->pRenderer->GetOverlayHeight();

			CryLogAlways("[CryUI] Initialize UISystem: %d x %d", width, height);
			m_pUISystem->Initialize(width, height);
		}

		EnableUpdate(IEnginePlugin::EUpdateStep::MainUpdate, true);
		break;
	}
	default:
		break;
	}
}

void CPlugin_CryUI::MainUpdate(float frameTime)
{
	if (m_pUISystem)
	{
		m_pUISystem->Update(frameTime);
	}
}

CRYREGISTER_SINGLETON_CLASS(CPlugin_CryUI)
