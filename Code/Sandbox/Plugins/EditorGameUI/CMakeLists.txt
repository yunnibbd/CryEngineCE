start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"CanvasAssetEditor.cpp"
		"CanvasCurveEditor.h"
		"CanvasDebugPane.h"
		"CanvasRuler.h"
		"EditorGameUI.cpp"
		"GameUIView.h"
		"StdAfx.cpp"
		"StdAfx.h"
)
end_sources()

CryEditorPlugin(EditorGameUI PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins")
target_include_directories(${THIS_PROJECT} PRIVATE
	"${CRYENGINE_DIR}/Code/CryPlugins/CryGameUI/Interface"
	"${CRYENGINE_DIR}/Code/Sandbox/EditorQt")
