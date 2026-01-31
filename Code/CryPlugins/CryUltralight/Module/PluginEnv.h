#pragma once

class CCryUltralightSystem;

namespace CryUltralight
{
	// Global plugin environment
	struct SPluginEnv
	{
		CCryUltralightSystem* pUltralightSystem = nullptr;
	};

	extern SPluginEnv* mEnv;
}