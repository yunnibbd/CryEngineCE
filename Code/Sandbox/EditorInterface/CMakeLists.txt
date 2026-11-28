start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"IEditor.h"
		"IUndoObject.h"
		"IUndoManager.h"
		"IAIManager.h"
		"IEditorMaterial.h"
		"IEditorMfcFree.h"
		"IPropertyType.h"
		"IViewportManager.h"
		"ILevelEditor.h"
)

end_sources()

CryFileContainer(EditorInterface SOLUTION_FOLDER Sandbox)
