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
)

end_sources()

CryEditorPlugin(EditorUQS_HistoryInspector PCH "StdAfx.cpp" SOLUTION_FOLDER "CryPlugins/CryUQS" MFC_FREE)
target_link_libraries (${THIS_PROJECT} PRIVATE
	Sandbox
	EditorCommon
)

target_include_directories(${THIS_PROJECT}
	PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/../.." "${CMAKE_CURRENT_SOURCE_DIR}/GeneratedFiles"
)

if(OPTION_UQS_SCHEMATYC_SUPPORT)
	target_include_directories(${THIS_PROJECT}
		PRIVATE "${CRYENGINE_DIR}/Code/CryEngine/CrySchematyc/Core/Interface"
		PRIVATE "${CRYENGINE_DIR}/Code/CryEngine/CrySchematyc/STDEnv/Interface"
	)
endif()
