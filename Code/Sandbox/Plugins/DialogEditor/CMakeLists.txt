start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"DialogEditorPlugin.cpp"
		"DialogEditorPlugin.h"
		"StdAfx.h"
		"StdAfx.cpp"
)

add_sources("Editor_Uber_Audio.cpp"
	SOURCE_GROUP "Root"
		"DialogEditorDialog.cpp"
		"DialogManager.cpp"
		"DialogScriptView.cpp"
		"DialogEditorDialog.h"
		"DialogManager.h"
		"DialogScriptView.h"
)


end_sources()

CryEditorPlugin(DialogEditorPlugin PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)

#necessary for ICryMannequin.h
target_include_directories(${THIS_PROJECT} PRIVATE "${CRYENGINE_DIR}/Code/CryEngine/CryAction")	
