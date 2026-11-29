// Copyright 2018-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "MainThread.h"
#include "Common.h"
#include "System.h"

namespace CryAudio
{
//////////////////////////////////////////////////////////////////////////
void CMainThread::ThreadEntry()
{
	while (m_doWork)
	{
		g_system.InternalUpdate();
	}
}

//////////////////////////////////////////////////////////////////////////
void CMainThread::SignalStopWork()
{
	m_doWork = false;
}

///////////////////////////////////////////////////////////////////////////
void CMainThread::Activate()
{
#if CRY_PLATFORM_WEB
	m_doWork = true;
#else
	if (!gEnv->pThreadManager->SpawnThread(this, "AudioMainThread"))
	{
		CryFatalError(R"(Error spawning "AudioMainThread" thread.)");
	}
#endif
}

///////////////////////////////////////////////////////////////////////////
void CMainThread::Deactivate()
{
	SignalStopWork();
#if !CRY_PLATFORM_WEB
	gEnv->pThreadManager->JoinThread(this, eJM_Join);
#endif
}

///////////////////////////////////////////////////////////////////////////
bool CMainThread::IsActive()
{
#if CRY_PLATFORM_WEB
	return m_doWork;
#else
	// JoinThread returns true if thread is not running.
	// JoinThread returns false if thread is still running
	return !gEnv->pThreadManager->JoinThread(this, eJM_TryJoin);
#endif
}

} // namespace CryAudio
