start_sources()
sources_platform(ALL)
add_sources("Editor_Uber_SmartObjects.cpp"
	SOURCE_GROUP "Root"
		"SmartObject.h"
		"SmartObject.cpp"
		"SmartObjectEditorPlugin.cpp"
		"SmartObjectEditorPlugin.h"
		"SmartObjectEditorBridge.cpp"
		"SmartObjectLibrary.cpp"
		"SmartObjectsEditorDialog.cpp"
		"SmartObjectsEditorDialog.h"
)

add_sources("NoUberFile"
	SOURCE_GROUP "MFC-free"
		"SmartObjectLibrary.h"
		"SmartObjectEditorBridge.h"
		"SmartObjectHelperObject.cpp"
		"SmartObjectHelperObject.h"
		"ItemDescriptionDlg.h"
		"ItemDescriptionDlg.cpp"
		"SmartObjectActionDialog.cpp"
		"SmartObjectActionDialog.h"
		"SmartObjectListDialog.cpp"
		"SmartObjectListDialog.h"
		"SmartObjectClassDialog.cpp"
		"SmartObjectClassDialog.h"
		"SmartObjectEventDialog.cpp"
		"SmartObjectEventDialog.h"
		"SmartObjectHelperDialog.cpp"
		"SmartObjectHelperDialog.h"
		"SmartObjectPatternDialog.cpp"
		"SmartObjectPatternDialog.h"
		"SmartObjectStateDialog.cpp"
		"SmartObjectStateDialog.h"
		"SmartObjectTemplateDialog.cpp"
		"SmartObjectTemplateDialog.h"
	SOURCE_GROUP "Root"
		"StdAfx.h"
		"StdAfx.cpp"
		"Resource.h"
		"SmartObjectEditor.rc"
)

end_sources()

CryEditorPlugin(SmartObjectEditorPlugin PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" DISABLE_MFC)

target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt)	
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt/Include)
target_link_libraries(${THIS_PROJECT} PRIVATE Sandbox)
