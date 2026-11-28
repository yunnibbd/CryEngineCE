start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"DebugStyle.h"
		"FileInfo.h"
		"IEnvironmentConnection.h"
		"IFile.h"
		"IImpl.h"
		"IListener.h"
		"IObject.h"
		"IParameterConnection.h"
		"ISettingConnection.h"
		"ISwitchStateConnection.h"
		"ITriggerConnection.h"
		"ITriggerInfo.h"
		"Logger.h"
		"PluginPlatform.h"
		"PoolObject.h"
		"PoolObject_impl.h"
)

end_sources()

CryFileContainer(CryAudioCommon SOLUTION_FOLDER "CryEngine/Audio")
