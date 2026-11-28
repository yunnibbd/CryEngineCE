start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Editor"
		"Editor/MainEditorWindow.cpp"
		"Editor/MainEditorWindow.h"
		"Editor/Blueprints.cpp"
		"Editor/Blueprints.h"
		"Editor/Document.cpp"
		"Editor/Document.h"
		"Editor/DocSerializationContext.cpp"
		"Editor/DocSerializationContext.h"
		"Editor/ItemTypeName.cpp"
		"Editor/ItemTypeName.h"
		"Editor/SerializationHelpers.cpp"
		"Editor/SerializationHelpers.h"
		"Editor/Settings.cpp"
		"Editor/Settings.h"
		"Editor/QueryListProvider.cpp"
		"Editor/QueryListProvider.h"
		"Editor/EditorContext.cpp"
		"Editor/EditorContext.h"
		"Editor/QuerySimulator.cpp"
		"Editor/QuerySimulator.h"
		"Editor/CentralEventManager.h"
		"Editor/CentralEventManager.cpp"
	SOURCE_GROUP "Root"
		"DLLMain.cpp"
		"StdAfx.cpp"
		"StdAfx.h"
)

end_sources()

CryEditorPlugin(EditorUQS PCH "StdAfx.cpp" SOLUTION_FOLDER "CryPlugins/CryUQS" MFC_FREE)
target_link_libraries (${THIS_PROJECT} PRIVATE
	Sandbox
	CryUQS_DataSource_XML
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
