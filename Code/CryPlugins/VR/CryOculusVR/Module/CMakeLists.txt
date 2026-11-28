start_sources()
sources_platform(ALL)
add_sources("CryOculusVR_uber_0.cpp"
	SOURCE_GROUP "Interface"
		"../Interface/IHmdOculusRiftDevice.h"
		"../Interface/IOculusVRPlugin.h"
	SOURCE_GROUP "Root"
		"PluginDll.cpp"
		"PluginDll.h"
		"OculusTouchController.cpp"
		"OculusTouchController.h"
		"OculusDevice.cpp"
		"OculusDevice.h"
		"OculusResources.cpp"
		"OculusResources.h"
		"resource.h"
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
	CryEngineModule(CryOculusVR PCH "StdAfx.cpp" SOLUTION_FOLDER "CryPlugins")

	target_include_directories( ${THIS_PROJECT}
	PRIVATE
		"${CRYENGINE_DIR}/Code/SDKs/OculusSDK/LibOVR/Include"
		"${CRYENGINE_DIR}/Code/CryEngine/CryCommon"
	PUBLIC
		../Interface
	)
	
	target_link_libraries( ${THIS_PROJECT} PRIVATE oculus )
endif()
