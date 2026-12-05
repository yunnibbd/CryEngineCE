include_guard(GLOBAL)

set(emscripten_toolchain_file "cmake/Modules/Platform/Emscripten.cmake")
if(CRY_EMSCRIPTEN_ROOT AND EXISTS "${CRY_EMSCRIPTEN_ROOT}/upstream/emscripten/${emscripten_toolchain_file}")
	set(CRY_EMSCRIPTEN_ROOT "${CRY_EMSCRIPTEN_ROOT}/upstream/emscripten" CACHE PATH "Emscripten compiler directory" FORCE)
endif()
find_path(CRY_EMSCRIPTEN_ROOT NAMES "${emscripten_toolchain_file}"
	HINTS "$ENV{EMSDK}/upstream/emscripten" ENV PATH "${CMAKE_CURRENT_LIST_DIR}/../../../../../emsdk/upstream/emscripten"
	NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH DOC "Emscripten compiler directory (emsdk/upstream/emscripten)")
set(emscripten_toolchain "${CRY_EMSCRIPTEN_ROOT}/${emscripten_toolchain_file}")
if(NOT EXISTS "${emscripten_toolchain}")
	message(FATAL_ERROR "Install and activate Emscripten with emsdk, or set CRY_EMSCRIPTEN_ROOT to an installed emsdk directory.")
endif()

function(cry_prepare_web_emsdk)
	if(NOT CMAKE_HOST_WIN32 OR EXISTS "$ENV{EM_CONFIG}")
		return()
	endif()

	get_filename_component(emsdk_dir "${CRY_EMSCRIPTEN_ROOT}/../.." ABSOLUTE)
	if(NOT EXISTS "${emsdk_dir}/emsdk.bat")
		return()
	endif()

	set(emsdk_config "${emsdk_dir}/.emscripten")
	if(EXISTS "${CRY_EMSCRIPTEN_ROOT}/.emscripten")
		set(emsdk_config "${CRY_EMSCRIPTEN_ROOT}/.emscripten")
	elseif(NOT EXISTS "${emsdk_config}")
		set(version_file "${emsdk_dir}/upstream/.emsdk_version")
		set(sdk_release "")
		if(EXISTS "${version_file}")
			file(STRINGS "${version_file}" sdk_release LIMIT_COUNT 1 REGEX "^releases-[0-9a-f]+-64bit$")
		endif()
		if(NOT sdk_release)
			message(FATAL_ERROR "No installed emsdk release found in '${emsdk_dir}'. Install an SDK release and configure again.")
		endif()

		execute_process(COMMAND "$ENV{COMSPEC}" /d /c call emsdk.bat activate "sdk-${sdk_release}"
			WORKING_DIRECTORY "${emsdk_dir}" TIMEOUT 30 RESULT_VARIABLE activation_result
			OUTPUT_VARIABLE activation_log ERROR_VARIABLE activation_log)
		if(NOT activation_result STREQUAL "0" OR NOT EXISTS "${emsdk_config}")
			message(FATAL_ERROR "Could not activate the installed emsdk in '${emsdk_dir}' (result: ${activation_result}).\n"
				"${activation_log}")
		endif()
	endif()
	set(ENV{EM_CONFIG} "${emsdk_config}")
endfunction()

if(CMAKE_HOST_WIN32 AND CMAKE_GENERATOR STREQUAL "Ninja" AND NOT CMAKE_MAKE_PROGRAM)
	find_program(CMAKE_MAKE_PROGRAM NAMES ninja NO_CMAKE_FIND_ROOT_PATH)
	if(NOT CMAKE_MAKE_PROGRAM)
		set(vswhere "$ENV{ProgramFiles\(x86\)}/Microsoft Visual Studio/Installer/vswhere.exe")
		if(EXISTS "${vswhere}")
			execute_process(COMMAND "${vswhere}" -products * -prerelease -sort -utf8
				-find "Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe"
				OUTPUT_VARIABLE ninja_paths OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET ENCODING UTF-8)
			string(REGEX MATCH "^[^\r\n]+" visual_studio_ninja "${ninja_paths}")
			if(EXISTS "${visual_studio_ninja}")
				file(TO_CMAKE_PATH "${visual_studio_ninja}" visual_studio_ninja)
				set(CMAKE_MAKE_PROGRAM "${visual_studio_ninja}" CACHE FILEPATH "Ninja build program" FORCE)
			endif()
		endif()
	endif()
	if(NOT CMAKE_MAKE_PROGRAM)
		message(FATAL_ERROR "Install Ninja on PATH or install the Visual Studio C++ CMake tools for Windows.")
	endif()
endif()

# Keep protected calls (including nested Lua calls) on the Wasm stack so JSPI can suspend them.
set(EMSCRIPTEN_SYSTEM_PROCESSOR wasm64)
string(APPEND CMAKE_C_FLAGS_INIT " -sMEMORY64=1 -sSUPPORT_LONGJMP=wasm")
string(APPEND CMAKE_CXX_FLAGS_INIT " -sMEMORY64=1 -fwasm-exceptions")
cry_prepare_web_emsdk()
include("${emscripten_toolchain}")
set(CMAKE_SIZEOF_VOID_P 8)
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES CRY_EMSCRIPTEN_ROOT)

set(WEB TRUE)
set(BUILD_PLATFORM Web)
set(BUILD_CPU_ARCHITECTURE wasm64)
set(OUTPUT_DIRECTORY_NAME web_wasm64)
list(APPEND platform_defines "$<$<CONFIG:Release>:_RELEASE>")

function(wrap_whole_archive project target source)
	set(${target} "-Wl,--whole-archive;${${source}};-Wl,--no-whole-archive" PARENT_SCOPE)
endfunction()
