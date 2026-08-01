start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"Main.cpp"
)
end_sources()

CryConsoleApplication(FairyGUIPackageValidator SOLUTION_FOLDER "CryPlugins/FairyGUI/Tools")
target_include_directories(${THIS_PROJECT}
	PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/../.."
		"${CMAKE_CURRENT_SOURCE_DIR}/../../Format"
		"${CMAKE_CURRENT_SOURCE_DIR}/../../Runtime"
)
target_link_libraries(${THIS_PROJECT} PRIVATE FairyGUIFormat FairyGUIRuntime)
