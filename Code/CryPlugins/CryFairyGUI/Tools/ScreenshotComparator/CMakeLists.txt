start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"Main.cpp"
		"ScreenshotComparison.cpp"
		"ScreenshotComparison.h"
)
end_sources()

CryConsoleApplication(FairyGUIScreenshotComparator SOLUTION_FOLDER "CryPlugins/FairyGUI/Tools")
target_compile_definitions(${THIS_PROJECT} PRIVATE NOT_USE_CRY_MEMORY_MANAGER)
