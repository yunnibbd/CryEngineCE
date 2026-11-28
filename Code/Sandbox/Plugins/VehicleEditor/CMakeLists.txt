start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"VehicleEditorPlugin.cpp"
		"VehicleEditorPlugin.h"
		"StdAfx.h"
		"StdAfx.cpp"
		"Resource.h"
)

add_sources("Editor_Uber_Vehicles.cpp"
	SOURCE_GROUP "Root"
		"PropertyCtrlExt.cpp"
		"VehicleComp.cpp"
		"VehicleData.cpp"
		"VehicleDialogComponent.cpp"
		"VehicleEditorDialog.cpp"
		"VehicleFXPanel.cpp"
		"VehicleHelperObject.cpp"
		"VehicleMovementPanel.cpp"
		"VehiclePaintsPanel.cpp"
		"VehiclePart.cpp"
		"VehiclePartsPanel.cpp"
		"VehiclePartsToolsPanel.cpp"
		"VehiclePartsToolsPanel.h"
		"VehiclePrototype.cpp"
		"VehicleSeat.cpp"
		"VehicleWeapon.cpp"
		"VehicleXMLHelper.cpp"
		"VehicleXMLLoader.cpp"
		"VehicleXMLSaver.cpp"
		"PropertyCtrlExt.h"
		"VehicleComp.h"
		"VehicleData.h"
		"VehicleDialogComponent.h"
		"VehicleEditorDialog.h"
		"VehicleFXPanel.h"
		"VehicleHelperObject.h"
		"VehicleModificationDialog.cpp"
		"VehicleModificationDialog.h"
		"VehicleMovementPanel.h"
		"VehiclePaintsPanel.h"
		"VehiclePart.h"
		"VehiclePartsPanel.h"
		"VehicleScaleDialog.cpp"
		"VehicleScaleDialog.h"
		"VehiclePrototype.h"
		"VehicleSeat.h"
		"VehicleWheelMasterDialog.cpp"
		"VehicleWheelMasterDialog.h"
		"VehicleWeapon.h"
		"VehicleXMLHelper.h"
		"VehicleXMLLoader.h"
		"VehicleXMLSaver.h"
)

end_sources()

CryEditorPlugin(VehicleEditorPlugin PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" DISABLE_MFC)

#Sandbox does not seem to be necessary, do not include it until necessary
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt)	
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt/Include)
target_link_libraries(${THIS_PROJECT} PRIVATE Sandbox)

target_include_directories( ${THIS_PROJECT} PRIVATE	"${CRYENGINE_DIR}/Code/CryEngine/CryAction")
