start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"StdAfx.h"
		"StdAfx.cpp"
)

add_sources("Uber_EditorPlugin_0.cpp"
	SOURCE_GROUP "Root"
		"MainWindow.cpp"
		"MainWindow.h"
		"GraphView.cpp"
		"GraphView.h"
		"GraphViewModel.cpp"
		"GraphViewModel.h"
		"Model.cpp"
		"Model.h"
		"Plugin.cpp"
		"Plugin.h"
)

end_sources()

CryEditorPlugin(DependencyGraph PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)
