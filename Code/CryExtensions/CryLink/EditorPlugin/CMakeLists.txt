start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"main.cpp"
		"StdAfx.cpp"
		"StdAfx.h"
)

end_sources()

CryEditorPlugin(EditorCryLink SOLUTION_FOLDER "Sandbox/Plugins/Extensions" MFC_FREE)
target_include_directories(${THIS_PROJECT} PRIVATE .. ../Interface)
