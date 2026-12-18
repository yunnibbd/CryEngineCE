start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"Controller.cpp"
		"Controller.h"
		"EnvironmentAssetType.h"
		"EnvironmentAssetType.cpp"
		"EnvironmentEditor.cpp"
		"EnvironmentEditor.h"
		"Utils.cpp"
		"Utils.h"
	SOURCE_GROUP "Plugin"
		"EditorEnvironment.qrc"
		"main.cpp"
		"stdafx.cpp"
		"stdafx.h"
	SOURCE_GROUP "UI"
		"UI/ConstantsWidget.cpp"
		"UI/ConstantsWidget.h"
		"UI/PathTracingPanel.h"
		"UI/GlobalIlluminationWidget.cpp"
		"UI/GlobalIlluminationWidget.h"
		"UI/CurveEditorWidget.cpp"
		"UI/CurveEditorWidget.h"
		"UI/PlayerWidget.cpp"
		"UI/PlayerWidget.h"
		"UI/VariablesWidget.cpp"
		"UI/VariablesWidget.h"
)

end_sources()

CryEditorPlugin(EditorEnvironment PCH "stdafx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)

target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt)	
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt/Include)
target_link_libraries(${THIS_PROJECT} PRIVATE Sandbox)
