start_sources()
sources_platform(ALL)
add_sources("EditorGameSDK.cpp"
	SOURCE_GROUP "EquipPack"
		"EquipPack/EquipPackDialog.cpp"
		"EquipPack/EquipPackDialog.h"
		"EquipPack/EquipPack.cpp"
		"EquipPack/EquipPackLib.cpp"
		"EquipPack/EquipPack.h"
		"EquipPack/EquipPackLib.h"
)

add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"StdAfx.h"
		"StdAfx.cpp"
		"main.cpp"
)

end_sources()

CryEditorPlugin(EditorGameSDK PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)

target_include_directories(${THIS_PROJECT} PRIVATE ..)
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt/Include)
target_include_directories(${THIS_PROJECT} BEFORE PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	../../EditorQt
)

target_link_libraries(${THIS_PROJECT} PRIVATE Sandbox)
