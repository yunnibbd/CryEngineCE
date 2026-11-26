start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Unit"
		"Unit/BusinessEventBridgeTests.cpp"
		"Unit/ByteBufferTests.cpp"
		"Unit/GoldenRenderTests.cpp"
		"Unit/GoldenMatrixTests.cpp"
		"Unit/LifecycleStressTests.cpp"
		"Unit/PackageCorruptionTests.cpp"
		"Unit/PackageParserTests.cpp"
		"Unit/PerformanceTests.cpp"
		"Unit/RendererCoreTests.cpp"
		"Unit/ResourceLifecycleTests.cpp"
		"Unit/RuntimeCoreTests.cpp"
		"Unit/TestAssets.cpp"
		"Unit/TestAssets.h"
		"Unit/TestHarness.cpp"
		"Unit/TestHarness.h"
		"Unit/VisualComparisonTests.cpp"
		"../Tools/ScreenshotComparator/ScreenshotComparison.cpp"
		"../Tools/ScreenshotComparator/ScreenshotComparison.h"
		"../../../CryEngine/RenderDll/Common/UI2D/UI2DFramePool.cpp"
		"../../../CryEngine/RenderDll/Common/UI2D/UI2DFramePool.h"
)
end_sources()

CryConsoleApplication(FairyGUIUnitTest SOLUTION_FOLDER "CryPlugins/FairyGUI/Tests")
target_compile_definitions(${THIS_PROJECT} PRIVATE
	NOT_USE_CRY_MEMORY_MANAGER
	FORCE_STANDARD_ASSERT
	FAIRYGUI_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
target_include_directories(${THIS_PROJECT}
	PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/.."
		"${CMAKE_CURRENT_SOURCE_DIR}/../Format"
		"${CMAKE_CURRENT_SOURCE_DIR}/../Runtime"
		"${CRYENGINE_DIR}/Code/CryEngine/RenderDll/Common/UI2D"
)
target_link_libraries(${THIS_PROJECT} PRIVATE FairyGUIFormat FairyGUIRuntime)

enable_testing()
add_test(NAME FairyGUIUnitTest COMMAND FairyGUIUnitTest)
add_test(NAME FairyGUIBoundaryCheck
	COMMAND "${CMAKE_COMMAND}"
		"-DFAIRYGUI_ROOT=${CMAKE_CURRENT_SOURCE_DIR}/.."
		-P "${CRYENGINE_DIR}/Tools/CI/check_fairygui_boundaries.cmake")
add_test(NAME FairyGUIAssetManifestCheck
	COMMAND "${CMAKE_COMMAND}"
		"-DREPOSITORY_ROOT=${CRYENGINE_DIR}"
		-P "${CRYENGINE_DIR}/Tools/CI/check_fairygui_assets.cmake")
add_test(NAME FairyGUIDependencyCheck
	COMMAND "${CMAKE_COMMAND}"
		"-DREPOSITORY_ROOT=${CRYENGINE_DIR}"
		-P "${CRYENGINE_DIR}/Tools/CI/check_fairygui_dependencies.cmake")
set_tests_properties(FairyGUIUnitTest PROPERTIES LABELS "fairygui;unit" TIMEOUT 120)
set_tests_properties(FairyGUIBoundaryCheck PROPERTIES LABELS "fairygui;architecture" TIMEOUT 30)
set_tests_properties(FairyGUIAssetManifestCheck PROPERTIES LABELS "fairygui;reproducibility" TIMEOUT 30)
set_tests_properties(FairyGUIDependencyCheck PROPERTIES LABELS "fairygui;reproducibility" TIMEOUT 30)

if(FAIRYGUI_PERFORMANCE_BASELINE)
	get_filename_component(_fairygui_performance_baseline
		"${FAIRYGUI_PERFORMANCE_BASELINE}" ABSOLUTE BASE_DIR "${CRYENGINE_DIR}")
	if(NOT EXISTS "${_fairygui_performance_baseline}")
		message(FATAL_ERROR
			"FAIRYGUI_PERFORMANCE_BASELINE does not exist: ${_fairygui_performance_baseline}")
	endif()
	set(_fairygui_performance_candidate
		"${CMAKE_CURRENT_BINARY_DIR}/fairygui_performance_$<CONFIG>.json")
	add_test(NAME FairyGUIPerformanceMetrics
		COMMAND "${CMAKE_COMMAND}" -E env
			"FAIRYGUI_PERFORMANCE_OUTPUT=${_fairygui_performance_candidate}"
			"$<TARGET_FILE:FairyGUIUnitTest>")
	add_test(NAME FairyGUIPerformanceBaselineCheck
		COMMAND "${CMAKE_COMMAND}"
			"-DFAIRYGUI_PERFORMANCE_BASELINE=${_fairygui_performance_baseline}"
			"-DFAIRYGUI_PERFORMANCE_CANDIDATE=${_fairygui_performance_candidate}"
			-P "${CRYENGINE_DIR}/Tools/CI/check_fairygui_performance.cmake")
	set_tests_properties(FairyGUIPerformanceMetrics PROPERTIES
		LABELS "fairygui;performance" TIMEOUT 120)
	set_tests_properties(FairyGUIPerformanceBaselineCheck PROPERTIES
		LABELS "fairygui;performance" TIMEOUT 30 DEPENDS FairyGUIPerformanceMetrics)
endif()
