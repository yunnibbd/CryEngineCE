cmake_minimum_required(VERSION 3.21)

# Both VS projects can be requested at once. Only one Ninja process may update this tree.
file(LOCK "${web_build_dir}/CMakeFiles/cry-web-build.lock")
set(toolchain "${engine_dir}/Tools/CMake/toolchain/web/Web-Emscripten.cmake")
if(EXISTS "${web_build_dir}/CMakeCache.txt")
	load_cache("${web_build_dir}" READ_WITH_PREFIX existing_ CMAKE_HOME_DIRECTORY CMAKE_GENERATOR CMAKE_TOOLCHAIN_FILE)
	get_filename_component(existing_source "${existing_CMAKE_HOME_DIRECTORY}" REALPATH)
	get_filename_component(existing_toolchain "${existing_CMAKE_TOOLCHAIN_FILE}" REALPATH BASE_DIR "${web_build_dir}")
	get_filename_component(expected_toolchain "${toolchain}" REALPATH)
	if(NOT existing_source STREQUAL web_source_dir OR NOT existing_CMAKE_GENERATOR STREQUAL "Ninja" OR NOT existing_toolchain STREQUAL expected_toolchain)
		message(FATAL_ERROR "CRY_WEB_BUILD_DIR '${web_build_dir}' contains a different project or toolchain. Select its Web build or choose an empty directory.")
	endif()
endif()

if(web_size_cache OR NOT EXISTS "${web_build_dir}/build.ninja")
	if(web_size_cache)
		message(STATUS "Configuring the size-optimized Web build in ${web_build_dir}")
		set(options -G Ninja -C "${web_size_cache}"
			"-DCMAKE_TOOLCHAIN_FILE=${toolchain}" "-DCRYENGINE_DIR=${engine_dir}"
			-DCMAKE_BUILD_TYPE=Release "-DOUTPUT_DIRECTORY:PATH=${web_build_dir}/bin"
			-DCRY_WEB_SIZE_OPTIMIZED_BUILD:INTERNAL=ON "-DCRY_WEB_LIGHTWEIGHT_BUILD:INTERNAL=${web_lite_preset}"
			-DCRY_WEB_OPTIMIZE_SIZE=ON
			"-DCRY_WEB_PACKAGE_LAYOUT:FILEPATH=${web_package_layout}"
			"-DCRY_WEB_SHADER_MANIFEST:FILEPATH=" "-DCRY_WEB_SHADER_LIBRARY:PATH=${web_shader_library}"
			"-DPython3_EXECUTABLE:FILEPATH=${web_python}")
		if(web_lite_preset)
			file(READ "${web_package_layout}" layout)
			string(JSON enabled_effects_type ERROR_VARIABLE layout_error TYPE "${layout}" projectResources enabledEffects)
			if(NOT enabled_effects_type STREQUAL "ARRAY")
				message(FATAL_ERROR "Lightweight Web packaging needs projectResources.enabledEffects in '${web_package_layout}'.")
			endif()
			list(APPEND options -DCRY_WEB_AUDIO_MP3=OFF -DCRY_WEB_COMPRESSION=brotli-11 -DCRY_WEB_RESOURCE_PROFILE=project-text)
			set(ENV{CRY_WEB_PACKAGE_COMPRESSION} "brotli-11")
			set(ENV{CRY_WEB_PACKAGE_RESOURCES} "project-text")
		endif()
	elseif(web_source_dir STREQUAL engine_dir)
		set(options --preset web-wasm64 "-DPROJECT_CRYENGINE_GAMESDK=${gamesdk}")
	else()
		# A game project's Code directory owns its CMake project and game module.
		set(options -G Ninja "-DCMAKE_TOOLCHAIN_FILE=${toolchain}" "-DCRYENGINE_DIR=${engine_dir}" -DOPTION_ENGINE=ON -DCMAKE_BUILD_TYPE=Release)
	endif()
	if(emscripten_root)
		list(APPEND options "-DCRY_EMSCRIPTEN_ROOT:PATH=${emscripten_root}")
	endif()
	execute_process(COMMAND "${CMAKE_COMMAND}" -S "${web_source_dir}" -B "${web_build_dir}" ${options} "-DSDK_DIR=${sdk_dir}"
		WORKING_DIRECTORY "${web_source_dir}" COMMAND_ERROR_IS_FATAL ANY)
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" --build "${web_build_dir}" --target "${web_target}" COMMAND_ERROR_IS_FATAL ANY)
