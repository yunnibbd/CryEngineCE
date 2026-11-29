if(CMAKE_VERSION VERSION_LESS 3.21)
	message(FATAL_ERROR "Web build targets require CMake 3.21 or newer for platform presets.")
endif()

set(CRY_WEB_BUILD_DIR "${CMAKE_SOURCE_DIR}/solutions_cmake/web_wasm64" CACHE PATH "Separate Emscripten build directory used by the Visual Studio Web projects")
set(CRY_EMSCRIPTEN_ROOT "" CACHE PATH "Emscripten compiler directory for a new Web build (defaults to the active emsdk)")

get_filename_component(web_build_dir "${CRY_WEB_BUILD_DIR}" REALPATH BASE_DIR "${CMAKE_BINARY_DIR}")
get_filename_component(native_build_dir "${CMAKE_BINARY_DIR}" REALPATH)
get_filename_component(web_source_dir "${CMAKE_SOURCE_DIR}" REALPATH)
if(NOT CRY_WEB_BUILD_DIR OR web_build_dir STREQUAL native_build_dir OR web_build_dir STREQUAL web_source_dir)
	message(FATAL_ERROR "Choose a CRY_WEB_BUILD_DIR separate from the native build and source directories.")
endif()

function(cry_add_web_build_target target folder)
	add_custom_target(${target}
		COMMAND "${CMAKE_COMMAND}"
			"-Dweb_target=${target}"
			"-Dweb_build_dir=${web_build_dir}"
			"-Dweb_source_dir=${web_source_dir}"
			"-Dengine_dir=${CRYENGINE_DIR}"
			"-Dsdk_dir=${SDK_DIR}"
			"-Demscripten_root=${CRY_EMSCRIPTEN_ROOT}"
			"-Dgamesdk=$<BOOL:${PROJECT_CRYENGINE_GAMESDK}>"
			-P "${TOOLS_CMAKE_DIR}/BuildWebTarget.cmake"
		SOURCES ${ARGN}
		USES_TERMINAL VERBATIM
	)
	set_target_properties(${target} PROPERTIES EXCLUDE_FROM_DEFAULT_BUILD TRUE)
	set_solution_folder("${folder}" ${target})
endfunction()
