start_sources()
sources_platform(ALL)
add_sources("CryEmulatorVR_uber_0.cpp"
	SOURCE_GROUP "Root"
		"PluginDll.cpp"
		"PluginDll.h"
		"HMDDeviceEmulator.cpp"
		"HMDDeviceEmulator.h"
		"StdAfx.cpp"
		"StdAfx.h"
)

add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"StdAfx.cpp"
)

end_sources()

# We currently only build the oculus library for Windows
if (WINDOWS)
	CryEngineModule(CryEmulatorVR PCH "StdAfx.cpp" SOLUTION_FOLDER "CryPlugins")

	target_include_directories( ${THIS_PROJECT}
	PRIVATE
		"${CRYENGINE_DIR}/Code/CryEngine/CryCommon"
	)
	
	target_link_libraries(${THIS_PROJECT})
endif()
