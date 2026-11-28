start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Editor"
		"Editor/MainEditorWindow.cpp"
		"Editor/MainEditorWindow.h"
	SOURCE_GROUP "Root"
		"DLLMain.cpp"
		"StdAfx.cpp"
		"StdAfx.h"
		"resource.h"
)

end_sources()

CryEditorPlugin(EditorUDR PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)

target_link_libraries (${THIS_PROJECT} PRIVATE
	Sandbox
	EditorCommon
)
