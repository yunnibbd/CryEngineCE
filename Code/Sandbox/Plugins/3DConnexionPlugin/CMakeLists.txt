start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"main.cpp"
		"3DConnexionDriver.cpp"
		"3DConnexionDriver.h"
		"StdAfx.h"
		"StdAfx.cpp"
)

end_sources()

CryEditorPlugin(3DConnexionPlugin PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)
target_include_directories(${THIS_PROJECT} PRIVATE ..)
