start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"ControlInfo.h"
		"FileImportInfo.h"
		"IConnection.h"
		"IImpl.h"
		"IItem.h"
		"ModelUtils.h"
		"SharedData.h"
)

end_sources()

CryFileContainer(EditorAudioControlsEditorCommon SOLUTION_FOLDER "Sandbox/Plugins/EditorAudioControlsEditor")
