start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Source Files"
		"Main.cpp"
	SOURCE_GROUP "Browser"
		"AssetWorker.js"
		"BrowserInput.js"
		"Preload.js"
		"Shell.html"
)
end_sources()

if(COMMAND cry_add_web_build_target)
	cry_add_web_build_target(WebLauncher "Launcher" ${SOURCES})
	return()
endif()

function(add_web_launcher target output_name output_directory)
	set(OPTION_LAUNCHER_EXECUTABLE "${output_name}")
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${output_directory}")
	CryLauncher(${target} SOLUTION_FOLDER "Launcher")
	set_target_properties(${target} PROPERTIES SUFFIX ".html")
	target_link_libraries(${target} PRIVATE SDL2 freetype)
	if(AUDIO_SDL_MIXER)
		target_link_libraries(${target} PRIVATE sdl_mixer)
	endif()
	target_link_options(${target} PRIVATE
		"SHELL:--pre-js \"${CMAKE_CURRENT_SOURCE_DIR}/Preload.js\""
		"SHELL:--pre-js \"${CMAKE_CURRENT_SOURCE_DIR}/BrowserInput.js\""
		"SHELL:--shell-file \"${CMAKE_CURRENT_SOURCE_DIR}/Shell.html\""
		"-sEXPORTED_RUNTIME_METHODS=ccall"
		"-sFORCE_FILESYSTEM=1"
		"-lidbfs.js"
		"-sALLOW_MEMORY_GROWTH=1"
		"-sJSPI=1"
		"-sSTACK_SIZE=2097152"
		${ARGN}
	)
	if(CRY_WEB_PHYSICS_THREAD)
		target_link_options(${target} PRIVATE "-sPTHREAD_POOL_SIZE=1")
	endif()
	set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/Preload.js" "${CMAKE_CURRENT_SOURCE_DIR}/BrowserInput.js"
		"${CMAKE_CURRENT_SOURCE_DIR}/Shell.html" "${CMAKE_CURRENT_SOURCE_DIR}/AssetWorker.js")
	if(NOT CMAKE_CONFIGURATION_TYPES)
		# Ninja must relink when an Emscripten output is missing even if the HTML still exists.
		set(web_launcher_byproducts
			"${output_directory}/${OPTION_LAUNCHER_EXECUTABLE}.wasm"
			"${output_directory}/${OPTION_LAUNCHER_EXECUTABLE}.js"
			"${output_directory}/AssetWorker.js")
	endif()
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/AssetWorker.js"
			"$<TARGET_FILE_DIR:${target}>/AssetWorker.js"
		BYPRODUCTS ${web_launcher_byproducts}
		VERBATIM
	)
endfunction()

add_web_launcher(WebLauncher "${OPTION_LAUNCHER_EXECUTABLE}" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
if(NOT CRY_WEB_LIGHTWEIGHT_BUILD)
	# Link the same 64-bit engine libraries with Wasm32 memory and table indices for browsers without Memory64.
	add_web_launcher(WebLauncherWasm32 "${OPTION_LAUNCHER_EXECUTABLE}-wasm32"
		"${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/wasm32" "-sMEMORY64=2")
endif()

set(CRY_WEB_COOKED_RESOURCES "" CACHE PATH "Directory containing the cooked project resources")
set(CRY_WEB_PACKAGE_LAYOUT "" CACHE FILEPATH "Resource group layout for the Web package (defaults to the project's WebPackage.json)")
set(web_package_layout "${CRY_WEB_PACKAGE_LAYOUT}")
if(NOT web_package_layout AND PROJECT_BUILD AND EXISTS "${PROJECT_DIR}/WebPackage.json")
	get_filename_component(web_package_layout "${PROJECT_DIR}/WebPackage.json" ABSOLUTE)
endif()
set(CRY_WEB_STARTUP_BUDGET "67108864" CACHE STRING "Startup resource budget in bytes")
# Older builds saved the generic default as a numeric value.
if(DEFINED CACHE{CRY_WEB_PROJECT_TYPE} AND NOT DEFINED CACHE{CRY_WEB_RESIDENT_BUDGET_MIGRATED}
	AND CRY_WEB_RESIDENT_BUDGET STREQUAL "536870912")
	unset(CRY_WEB_RESIDENT_BUDGET CACHE)
endif()
set(CRY_WEB_RESIDENT_BUDGET "auto" CACHE STRING "Maximum resident resource bytes, or auto for the project default")
set(CRY_WEB_RESIDENT_BUDGET_MIGRATED ON CACHE INTERNAL "Migrated the old Web resident resource budget default")
set(CRY_WEB_COMPRESSION "none" CACHE STRING "HTTP compression for the Web package")
set_property(CACHE CRY_WEB_COMPRESSION PROPERTY STRINGS none gzip brotli brotli-11)
if(PROJECT_CRYENGINE_GAMESDK)
	set(web_project_type gamesdk)
	set(web_profiles full)
else()
	set(web_project_type standalone)
	set(web_profiles standalone standalone-on-demand project project-on-demand project-text full)
endif()
list(GET web_profiles 0 web_default_profile)
if(CRY_WEB_PROJECT_TYPE STREQUAL "standalone" AND web_project_type STREQUAL "gamesdk" AND NOT CRY_WEB_RESOURCE_PROFILE STREQUAL "full")
	unset(CRY_WEB_RESOURCE_PROFILE CACHE)
endif()
set(CRY_WEB_PROJECT_TYPE "${web_project_type}" CACHE INTERNAL "Game linked by WebLauncher")
set(CRY_WEB_RESOURCE_PROFILE "${web_default_profile}" CACHE STRING "Resources and Chinese font delivery for the Web package")
set_property(CACHE CRY_WEB_RESOURCE_PROFILE PROPERTY STRINGS ${web_profiles})
if(NOT CRY_WEB_RESOURCE_PROFILE IN_LIST web_profiles)
	message(FATAL_ERROR "Invalid CRY_WEB_RESOURCE_PROFILE for ${web_project_type}. Choose one of: ${web_profiles}")
endif()
set(CRY_WEB_SHADER_MANIFEST "" CACHE FILEPATH "Shader variants to build from generated HLSL")
set(CRY_WEB_SHADER_LIBRARY "" CACHE PATH "Prebuilt WebGPU shader cache pak or compiled shader directory")
if(CRY_WEB_SHADER_MANIFEST OR (CRY_WEB_COOKED_RESOURCES AND web_package_layout))
	find_package(Python3 REQUIRED COMPONENTS Interpreter)
endif()
set(web_shader_tools "${CRYENGINE_DIR}/Tools/WebShaderTools")
set(web_dxc_search HINTS "${web_shader_tools}/DXC/bin/x64" ENV VULKAN_SDK PATH_SUFFIXES Bin NO_CMAKE_FIND_ROOT_PATH)
set(web_tint_search HINTS "${web_shader_tools}/Dawn/bin" NO_CMAKE_FIND_ROOT_PATH)
# Let find_program search again when a tool has been moved.
foreach(tool IN ITEMS CRY_WEB_DXC CRY_WEB_TINT)
	if(${tool} AND NOT EXISTS "${${tool}}")
		unset(${tool} CACHE)
	endif()
endforeach()
if(CRY_WEB_SHADER_MANIFEST)
	find_program(CRY_WEB_DXC NAMES dxc ${web_dxc_search} REQUIRED)
	find_program(CRY_WEB_TINT NAMES tint ${web_tint_search} REQUIRED)
	set(shader_output "${CMAKE_BINARY_DIR}/WebShaders")
	add_custom_command(OUTPUT "${shader_output}/shaders.json"
		COMMAND "${Python3_EXECUTABLE}" "${CRYENGINE_DIR}/Tools/CryVersionSelector/web_shader_compile.py"
			--manifest "${CRY_WEB_SHADER_MANIFEST}" --output "${shader_output}"
			--dxc "${CRY_WEB_DXC}" --tint "${CRY_WEB_TINT}" --depfile "${shader_output}/shaders.d"
		DEPENDS "${CRY_WEB_SHADER_MANIFEST}" "${CRYENGINE_DIR}/Tools/CryVersionSelector/web_shader_compile.py"
		DEPFILE "${shader_output}/shaders.d"
		BYPRODUCTS "${shader_output}/.shader-cache.json" "${shader_output}/webshaders.pak"
		VERBATIM
	)
	add_custom_target(WebShaders DEPENDS "${shader_output}/shaders.json")
	set(web_package_shaders --shaders "${shader_output}")
	set_solution_folder("Launcher" WebShaders)
elseif(CRY_WEB_SHADER_LIBRARY)
	set(web_package_shaders --shaders "${CRY_WEB_SHADER_LIBRARY}")
elseif(CMAKE_HOST_WIN32 AND CRY_WEB_COOKED_RESOURCES AND web_package_layout
	AND NOT EXISTS "${CRY_WEB_COOKED_RESOURCES}/Engine/Shaders/WebGPU/ShaderCache.pak"
	AND NOT EXISTS "${CRY_WEB_COOKED_RESOURCES}/Engine/Shaders/WebGPU/shaders.json")
	include("${TOOLS_CMAKE_DIR}/ShaderCache.cmake")
	find_program(CRY_WEB_SHADER_CACHE_GEN NAMES ShaderCacheGen
		HINTS "${CRYENGINE_DIR}/bin/win_x64" NO_CMAKE_FIND_ROOT_PATH)
	find_program(CRY_WEB_DXC NAMES dxc ${web_dxc_search})
	find_program(CRY_WEB_TINT NAMES tint ${web_tint_search})
	set(web_shader_cache "${CMAKE_BINARY_DIR}/Engine/Shaders/WebGPU/ShaderCache.pak")
	if(NOT EXISTS "${web_shader_cache}")
		set(missing_shader_tools)
		foreach(tool IN ITEMS CRY_WEB_DXC CRY_WEB_TINT CRY_WEB_SHADER_CACHE_GEN)
			if(NOT EXISTS "${${tool}}" OR IS_DIRECTORY "${${tool}}")
				list(APPEND missing_shader_tools "${tool}")
			endif()
		endforeach()
		if(missing_shader_tools)
			list(JOIN missing_shader_tools ", " missing_shader_tools)
			string(CONCAT web_shader_tools_error
				"Web packaging requires these shader tools: ${missing_shader_tools}. "
				"Install the tools or set their executable paths, then configure the Web build again. "
				"See Documentation/WebLauncher.md under Shader compilation.")
			message(WARNING "${web_shader_tools_error}")
		endif()
	endif()
	set(shader_host_libraries)
	if(CRY_WEB_SHADER_CACHE_GEN)
		get_filename_component(shader_host_dir "${CRY_WEB_SHADER_CACHE_GEN}" DIRECTORY)
		foreach(library IN ITEMS CryRenderD3D11.dll CrySystem.dll)
			if(EXISTS "${shader_host_dir}/${library}")
				list(APPEND shader_host_libraries "${shader_host_dir}/${library}")
			endif()
		endforeach()
	endif()
	if(web_shader_tools_error)
		add_custom_target(WebShaders
			COMMAND "${CMAKE_COMMAND}" -E echo "${web_shader_tools_error}"
			COMMAND "${CMAKE_COMMAND}" -E false
			VERBATIM)
	else()
		cry_add_shader_cache(WebShaders webgpu "${web_shader_cache}" "${CRY_WEB_SHADER_CACHE_GEN}"
			"${CRY_WEB_DXC}" "${CRY_WEB_TINT}" ${shader_host_libraries})
	endif()
	set(web_package_shaders --shaders "${web_shader_cache}")
	set_solution_folder("Launcher" WebShaders)
endif()
function(add_web_package_target target)
	cmake_parse_arguments(package "SANDBOX;WASM64_ONLY" "" "" ${ARGN})
	if(web_shader_tools_error)
		add_custom_target(${target} DEPENDS WebShaders)
		set_solution_folder("Launcher" ${target})
		return()
	endif()
	set(linked_targets "$<FILTER:$<TARGET_PROPERTY:WebLauncher,LINK_LIBRARIES>,INCLUDE,^[A-Za-z_][A-Za-z0-9_.+-]*$>")
	set(web_package_script "${CRYENGINE_DIR}/Tools/CryVersionSelector/web_package.py")
	set(launcher_targets WebLauncher)
	set(wasm32_argument)
	if(TARGET WebLauncherWasm32 AND NOT package_WASM64_ONLY)
		list(APPEND launcher_targets WebLauncherWasm32)
		set(wasm32_argument --wasm32-launcher "$<TARGET_FILE:WebLauncherWasm32>")
	endif()
	set(resident_budget_argument)
	if(NOT CRY_WEB_RESIDENT_BUDGET STREQUAL "auto")
		set(resident_budget_argument --resident-budget "${CRY_WEB_RESIDENT_BUDGET}")
	endif()
	set(prepare_dependencies)
	set(package_options)
	if(package_SANDBOX)
		# Start the publisher in a fresh interpreter so it also sees a first-time user-site install.
		set(prepare_dependencies COMMAND "${Python3_EXECUTABLE}" "${web_package_script}"
			--prepare-sandbox-dependencies --layout "${web_package_layout}")
		# Let Ninja forward the packager's progress while it runs.
		set(package_options COMMENT "Packaging Web build" USES_TERMINAL)
	endif()
	add_custom_target(${target}
		${prepare_dependencies}
		COMMAND "${Python3_EXECUTABLE}" "${web_package_script}"
			--launcher "$<TARGET_FILE:WebLauncher>"
			${wasm32_argument}
			--resources "${CRY_WEB_COOKED_RESOURCES}"
			--layout "${web_package_layout}"
			--startup-budget "${CRY_WEB_STARTUP_BUDGET}"
			${resident_budget_argument}
			--project-type "${web_project_type}"
			--linked-modules "$<JOIN:${linked_targets},$<COMMA>>"
			${package_UNPARSED_ARGUMENTS}
			--output "${CMAKE_BINARY_DIR}/WebPackage"
			${web_package_shaders}
		DEPENDS ${launcher_targets}
		${package_options}
		VERBATIM
	)
	if(TARGET WebShaders)
		add_dependencies(${target} WebShaders)
	endif()
	set_solution_folder("Launcher" ${target})
endfunction()

function(add_web_size_package_target target build_target subdir initial_cache shader_library)
	get_filename_component(source_dir "${CMAKE_SOURCE_DIR}" REALPATH)
	set(lite_preset OFF)
	if(target STREQUAL "WebPackage-Lite")
		set(lite_preset ON)
	endif()
	add_custom_target(${target}
		COMMAND "${CMAKE_COMMAND}"
			"-Dweb_target=${build_target}"
			"-Dweb_build_dir=${CMAKE_BINARY_DIR}/${subdir}"
			"-Dweb_source_dir=${source_dir}"
			"-Dengine_dir=${CRYENGINE_DIR}"
			"-Dsdk_dir=${SDK_DIR}"
			"-Dweb_size_cache=${initial_cache}"
			"-Dweb_lite_preset=${lite_preset}"
			"-Dweb_package_layout=${web_package_layout}"
			"-Dweb_shader_library=${shader_library}"
			"-Dweb_python=${Python3_EXECUTABLE}"
			-P "${TOOLS_CMAKE_DIR}/BuildWebTarget.cmake"
		USES_TERMINAL VERBATIM
		COMMENT "Building size-optimized Web package"
	)
	if(TARGET WebShaders)
		add_dependencies(${target} WebShaders)
	endif()
	set_solution_folder("Launcher" ${target})
endfunction()

function(add_web_size_package_targets)
	set(initial_cache "${CMAKE_CURRENT_BINARY_DIR}/WebPackageSizeCache.cmake")
	set(cache_content "")
	# Keep the project's feature options and SDK paths. CMake must determine build-local state again.
	get_cmake_property(cache_variables CACHE_VARIABLES)
	foreach(variable IN LISTS cache_variables)
		if(NOT variable MATCHES "^(CRY_WEB_|OPTION_|PLUGIN_|AUDIO_|USE_|METADATA_)" AND
		   NOT variable MATCHES "^(CRY_EMSCRIPTEN_ROOT|CMAKE_MAKE_PROGRAM|CMAKE_(C|CXX|EXE_LINKER)_FLAGS(_RELEASE)?)$")
			continue()
		endif()
		get_property(type CACHE "${variable}" PROPERTY TYPE)
		if(type STREQUAL "INTERNAL" OR type STREQUAL "STATIC")
			continue()
		endif()
		if(type STREQUAL "UNINITIALIZED")
			set(type STRING)
		endif()
		get_property(value CACHE "${variable}" PROPERTY VALUE)
		string(REPLACE "\\" "\\\\" value "${value}")
		string(REPLACE "\"" "\\\"" value "${value}")
		string(REPLACE "$" "\\$" value "${value}")
		string(APPEND cache_content "set(${variable} \"${value}\" CACHE ${type} \"\" FORCE)\n")
	endforeach()
	file(WRITE "${initial_cache}" "${cache_content}")
	set(shader_library "${CRY_WEB_SHADER_LIBRARY}")
	if(web_package_shaders)
		list(GET web_package_shaders 1 shader_library)
	endif()
	add_web_size_package_target(WebPackage-Sandbox-SizeOptimized WebPackage-Sandbox SizeOptimized "${initial_cache}" "${shader_library}")
	add_web_size_package_target(WebPackage-Sandbox-SizeOptimized-Wasm64 WebPackage-Sandbox-Wasm64 SizeOptimized "${initial_cache}" "${shader_library}")
	add_web_size_package_target(WebPackage-Lite WebPackage-Sandbox-Wasm64 Lightweight "${initial_cache}" "${shader_library}")
endfunction()

if(CRY_WEB_COOKED_RESOURCES AND web_package_layout)
	add_web_package_target(WebPackage --compression "${CRY_WEB_COMPRESSION}" --resource-profile "${CRY_WEB_RESOURCE_PROFILE}")
	foreach(format IN ITEMS none gzip brotli brotli-11)
		add_web_package_target(WebPackage-${format} --compression ${format} --resource-profile "${CRY_WEB_RESOURCE_PROFILE}")
	endforeach()
	# Sandbox passes the selected compression and resource profile through the build environment.
	add_web_package_target(WebPackage-Sandbox SANDBOX --progress)
	add_web_package_target(WebPackage-Sandbox-Wasm64 SANDBOX WASM64_ONLY --progress)
	if(NOT CRY_WEB_LIGHTWEIGHT_BUILD AND NOT CRY_WEB_SIZE_OPTIMIZED_BUILD AND
	   web_project_type STREQUAL "standalone" AND CMAKE_GENERATOR STREQUAL "Ninja")
		add_web_size_package_targets()
	endif()
endif()
