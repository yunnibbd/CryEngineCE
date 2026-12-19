if (NOT PLUGIN_CRYGAMEUI OR NOT (WINDOWS OR LINUX OR WEB OR MACOS) OR NOT OPTION_ENGINE OR OPTION_DEDICATED_SERVER)
	return()
endif()

start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Interface"
		"Interface/ICryGameUI.h"
		"Interface/CanvasSelection.h"
		"Interface/GameUIControlSchema.h"
	SOURCE_GROUP "Module"
		"Module/StdAfx.cpp"
		"Module/StdAfx.h"
		"Module/resource.h"
		"Module/CryGameUI.cpp"
	SOURCE_GROUP "Module\\\\Canvas"
		"Module/Canvas/Canvas.cpp"
		"Module/Canvas/Canvas.h"
		"Module/Canvas/CanvasAsset.cpp"
		"Module/Canvas/CanvasAsset.h"
		"Module/Canvas/CanvasAsset.inl"
		"Module/Canvas/CanvasLayout.cpp"
		"Module/Canvas/CanvasList.cpp"
	SOURCE_GROUP "Module\\\\Rendering"
		"Module/Rendering/CanvasRenderer.cpp"
		"Module/Rendering/CanvasRenderer.h"
		"Module/Rendering/WorldCanvas.cpp"
		"Module/Rendering/WorldCanvas.h"
	SOURCE_GROUP "Module\\\\Text"
		"Module/Text/UnicodeGraphemes.cpp"
		"Module/Text/UnicodeGraphemes.h"
		"Module/Text/UnicodeGraphemeData.inl"
		"Module/Text/WindowsImeCandidates.h"
	SOURCE_GROUP "Tests"
		"Tests/CanvasTests.cpp"
)
end_sources()

if (WEB)
	CryEngineModule(CryGameUI PCH "Module/StdAfx.cpp" SOLUTION_FOLDER "CryPlugins")
else()
	CryEngineModule(CryGameUI FORCE_SHARED PCH "Module/StdAfx.cpp" SOLUTION_FOLDER "CryPlugins")
endif()
target_include_directories(${THIS_PROJECT} PRIVATE "Module")
target_link_libraries(${THIS_PROJECT} PRIVATE freetype harfbuzz sheenbidi)
if (WINDOWS)
	target_link_libraries(${THIS_PROJECT} PRIVATE imm32)
elseif(LINUX OR WEB OR MACOS)
	target_link_libraries(${THIS_PROJECT} PRIVATE SDL2)
endif()
if(LINUX)
	# The common POSIX headers define translation helpers not used by every
	# individually compiled UI source file.
	target_compile_options(${THIS_PROJECT} PRIVATE -Wno-error=unused-function)
endif()
