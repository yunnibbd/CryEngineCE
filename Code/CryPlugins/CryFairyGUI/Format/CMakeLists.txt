start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"ByteBuffer.cpp"
		"ByteBuffer.h"
		"ComponentBlueprint.h"
		"ComponentBlueprintParser.cpp"
		"ComponentBlueprintParser.h"
		"FuiBlockIndex.cpp"
		"FuiBlockIndex.h"
		"FuiError.h"
		"FuiFormat.h"
		"FuiWireEnums.h"
		"OwnedBuffer.cpp"
		"OwnedBuffer.h"
		"PackageData.h"
		"PackageDump.cpp"
		"PackageDump.h"
		"PackageParser.cpp"
		"PackageParser.h"
		"Result.h"
)
end_sources()

CryEngineStaticModule(FairyGUIFormat SOLUTION_FOLDER "CryPlugins/FairyGUI")
target_include_directories(${THIS_PROJECT}
	PUBLIC
		"${CMAKE_CURRENT_SOURCE_DIR}"
)
target_compile_definitions(${THIS_PROJECT} PRIVATE FAIRYGUI_FORMAT_BUILD)
