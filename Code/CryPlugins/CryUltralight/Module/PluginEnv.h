#pragma once
#include "ICryUltralightSystem.h"

namespace CryUltralight
{
	// Global plugin environment
	struct SPluginEnv
	{
		ICryUltralightSystem* pUltralightSystem = nullptr;
	};

	extern SPluginEnv* mEnv;
}