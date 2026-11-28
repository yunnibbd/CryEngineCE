start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"FBXExporter.cpp"
		"FBXExporter.h"
		"FBXPlugin.cpp"
		"FBXPlugin.h"
		"FBXPlugin.rc"
		"FBXSettingsDlg.cpp"
		"FBXSettingsDlg.h"
		"resource.h"
		"StdAfx.cpp"
		"StdAfx.h"
)

end_sources()

CryEditorPlugin(FBXPlugin PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt)	
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt/Include)
target_link_libraries(${THIS_PROJECT} PRIVATE Wininet FbxSdk)
target_link_libraries(${THIS_PROJECT} PRIVATE Sandbox)
