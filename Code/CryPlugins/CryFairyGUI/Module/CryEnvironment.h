#pragma once

#include <CrySystem/ISystem.h>

namespace Cry::FairyGUI
{
// Monolithic builds expose gEnv as a reference-like global object while modular
// builds expose it as a pointer. Keep that platform distinction out of the
// runtime integration code and always hand callers a nullable pointer.
inline SSystemGlobalEnvironment* GetCryEnvironment()
{
#if defined(SYS_ENV_AS_STRUCT)
	return &gEnv;
#else
	return gEnv;
#endif
}
}
