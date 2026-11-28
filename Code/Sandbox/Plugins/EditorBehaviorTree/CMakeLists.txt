start_sources()
sources_platform(ALL)
add_sources("EditorBehaviorTree_Uber.cpp"
	SOURCE_GROUP "Editor"
		"MainWindow.h"
		"MainWindow.cpp"
		"TreePanel.h"
		"TreePanel.cpp"
		"BehaviorTreeDocument.h"
		"BehaviorTreeDocument.cpp"
)

add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"main.cpp"
		"StdAfx.cpp"
		"StdAfx.h"
)

end_sources()

CryEditorPlugin(EditorBehaviorTree PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)
target_include_directories(${THIS_PROJECT} PRIVATE .. GeneratedFiles)
