start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"CryLiveCreate.h"
		"CryLiveCreate.cpp"
		"LiveCreateCommands.h"
		"StdAfx.cpp"
		"StdAfx.h"
	SOURCE_GROUP "Source"
		"LiveCreateHost.h"
		"LiveCreateHost.cpp"
		"LiveCreateNativeFile.h"
		"LiveCreateNativeFile.cpp"
		"LiveCreateManager.h"
		"LiveCreateManager.cpp"
		"../CrySystem/NullImplementation/NullLiveCreate.h"
	SOURCE_GROUP "Source\\\\Commands"
		"LiveCreate_System.h"
		"LiveCreate_System.cpp"
		"LiveCreate_Objects.h"
		"LiveCreate_Objects.cpp"
	SOURCE_GROUP "Source\\\\Platforms"
		"PlatformHandler_GamePC.h"
		"PlatformHandler_GamePC.cpp"
		"PlatformHandler_Any.h"
		"PlatformHandler_Any.cpp"
		"Platform_Common/PlatformHandlerBase.h"
		"Platform_Common/PlatformHandlerBase.cpp"
)

end_sources()

CryEngineModule(CryLiveCreate PCH "StdAfx.cpp" SOLUTION_FOLDER "CryEngine")
target_include_directories( ${THIS_PROJECT} PRIVATE .. "${CRYENGINE_DIR}/Code/CryEngine/CryAction" )
