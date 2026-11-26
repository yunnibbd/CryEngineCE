if (NOT PLUGIN_CRYGAMEUI OR NOT (WINDOWS OR LINUX) OR NOT OPTION_ENGINE OR OPTION_DEDICATED_SERVER)
	return()
endif()

start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Interface"
		"Interface/ICryGameUI.h"
	SOURCE_GROUP "Module"
		"Module/StdAfx.cpp"
		"Module/StdAfx.h"
		"Module/resource.h"
		"Module/CryGameUI.cpp"
		"Module/Canvas.cpp"
		"Module/Canvas.h"
		"Module/CanvasAsset.cpp"
		"Module/CanvasAsset.h"
		"Module/CanvasAsset.inl"
		"Module/CanvasLayout.cpp"
		"Module/CanvasTests.cpp"
		"Module/UnicodeGraphemes.cpp"
		"Module/UnicodeGraphemes.h"
		"Module/UnicodeGraphemeData.inl"
		"Module/CanvasRenderer.cpp"
		"Module/CanvasRenderer.h"
		"Module/WorldCanvas.cpp"
		"Module/WorldCanvas.h"
)
end_sources()

CryEngineModule(CryGameUI FORCE_SHARED PCH "Module/StdAfx.cpp" SOLUTION_FOLDER "CryPlugins")
target_include_directories(${THIS_PROJECT} PRIVATE "Module")
target_link_libraries(${THIS_PROJECT} PRIVATE freetype)
if (WINDOWS)
	target_link_libraries(${THIS_PROJECT} PRIVATE imm32)
elseif(LINUX)
	target_link_libraries(${THIS_PROJECT} PRIVATE SDL2)
endif()
