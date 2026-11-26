start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Interface"
		"../Interface/FairyGuiBusinessEvents.h"
		"../Interface/FairyGuiEvents.h"
		"../Interface/FairyGuiHandles.h"
		"../Interface/FairyGuiTypes.h"
		"../Interface/FairyGuiVersion.h"
		"../Interface/IFairyGuiObject.h"
		"../Interface/IFairyGuiPlugin.h"
		"../Interface/IFairyGuiSystem.h"
		"../Interface/IUIRenderSurface.h"
	SOURCE_GROUP "Root"
		"CryFairyGuiPlugin.cpp"
		"CryFairyGuiPlugin.h"
		"CryFairyGuiSystem.cpp"
		"CryFairyGuiSystem.h"
		"CryRenderSurface.cpp"
		"CryRenderSurface.h"
		"CryEnvironment.h"
		"CryPlatformServices.cpp"
		"CryPlatformServices.h"
		"CryFontBackend.cpp"
		"CryFontBackend.h"
		"resource.h"
		"StdAfx.cpp"
		"StdAfx.h"
)
end_sources()

CryEngineModule(CryFairyGUI PCH "StdAfx.cpp" SOLUTION_FOLDER "CryPlugins/FairyGUI")
target_include_directories(${THIS_PROJECT}
	PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/.."
		"${CMAKE_CURRENT_SOURCE_DIR}/../Interface"
)
target_link_libraries(${THIS_PROJECT} PRIVATE FairyGUIRuntime FairyGUIFormat freetype harfbuzz)
