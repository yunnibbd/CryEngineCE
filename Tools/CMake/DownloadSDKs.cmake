if(EXISTS "${CRYENGINE_DIR}/Tools/branch_bootstrap/bootstrap.exe" OR (PROJECT_BUILD AND NOT OPTION_ENGINE))
	return()
endif()

# A launcher can also be built against an existing set of runtime modules.
if(MACOS AND DEFINED OPTION_ENGINE AND NOT OPTION_ENGINE)
	return()
endif()

set(native_sdks
	Alembic Audio BigDigits Brofiler CrashRpt DXC Detours LibTomCrypt LibTomMath Lua
	OSVR OculusSDK OpenVR Python Qt SDL2 SDL_mixer TangentBasisComputation VulkanSDK
	XT_13_4 astc-encoder boost curl expat-2.1.0 freetype hdf5 ilmbase jpeg jsmn
	libHttpClient libstrophe lz4 lzma lzss md5 ncurses netgen png16 qpOASES
	speex-1.0.5 spirv-cross squish-ccr tiff-4.0.4 zlib-1.2.11
)
if(MACOS)
	set(native_sdks
		BigDigits LibTomCrypt LibTomMath Lua TangentBasisComputation boost expat-2.1.0 freetype jpeg jsmn
		lz4 lzma lzss md5 qpOASES squish-ccr tiff-4.0.4 zlib-1.2.11
	)
elseif(WEB)
	list(REMOVE_ITEM native_sdks VulkanSDK spirv-cross)
endif()

set(missing_sdks)
foreach(sdk IN LISTS native_sdks)
	if(NOT IS_DIRECTORY "${SDK_DIR}/${sdk}")
		list(APPEND missing_sdks "${sdk}")
	endif()
endforeach()
if(NOT missing_sdks)
	return()
endif()

file(MAKE_DIRECTORY "${SDK_DIR}")
set(sdk_lock "${SDK_DIR}/.native-sdk-install.lock")
file(LOCK "${sdk_lock}" GUARD PROCESS TIMEOUT 600)
foreach(sdk IN LISTS missing_sdks)
	if(IS_DIRECTORY "${SDK_DIR}/${sdk}")
		list(REMOVE_ITEM missing_sdks "${sdk}")
	endif()
endforeach()
if(NOT missing_sdks)
	file(LOCK "${sdk_lock}" RELEASE)
	return()
endif()

set(sdk_archive "CRYENGINE_v5.7.0_SDKs.zip")
set(sdk_source "${CRYENGINE_DIR}/${sdk_archive}")
set(sdk_downloaded OFF)
if(NOT EXISTS "${sdk_source}")
	set(sdk_source "${CMAKE_CURRENT_BINARY_DIR}/${sdk_archive}")
	set(sdk_downloaded ON)
	file(DOWNLOAD
		"https://github.com/CRYTEK/CRYENGINE_ReadMe/releases/download/5.7.0/${sdk_archive}"
		"${sdk_source}" STATUS download_status SHOW_PROGRESS
	)
	list(GET download_status 0 download_code)
	if(NOT download_code EQUAL 0)
		file(REMOVE "${sdk_source}")
		message(FATAL_ERROR "Could not download CRYENGINE SDKs: ${download_status}")
	endif()
endif()

string(RANDOM LENGTH 10 sdk_stage_id)
set(sdk_staging "${SDK_DIR}/.native-sdks-${sdk_stage_id}")
file(MAKE_DIRECTORY "${sdk_staging}")
message(STATUS "Extracting native SDKs")
execute_process(
	COMMAND "${CMAKE_COMMAND}" -E tar xf "${sdk_source}" ${missing_sdks}
	WORKING_DIRECTORY "${sdk_staging}"
	RESULT_VARIABLE extract_code
)
if(NOT extract_code EQUAL 0)
	file(REMOVE_RECURSE "${sdk_staging}")
	message(FATAL_ERROR "Could not extract native SDKs from ${sdk_source}")
endif()
# Drop managed tools and bindings from the native SDKs.
file(REMOVE
	"${sdk_staging}/Brofiler/Brofiler.exe"
	"${sdk_staging}/Brofiler/Brofiler.exe.config"
	"${sdk_staging}/Brofiler/Brofiler.pdb"
)
file(REMOVE_RECURSE
	"${sdk_staging}/zlib-1.2.11/contrib/dotzlib"
	"${sdk_staging}/SDL_mixer/external/mpg123-1.25.6/ports/MSVC++/2008clr"
)
file(GLOB_RECURSE managed_sdk_sources LIST_DIRECTORIES FALSE
	"${sdk_staging}/*.cs" "${sdk_staging}/*.csproj" "${sdk_staging}/*.mdb" "${sdk_staging}/*.nupkg")
# Tix uses the .cs extension for Tcl color schemes.
list(FILTER managed_sdk_sources EXCLUDE REGEX "/netgen/tix[0-9.]+/pref/")
if(managed_sdk_sources)
	file(REMOVE ${managed_sdk_sources})
endif()
foreach(sdk IN LISTS missing_sdks)
	file(RENAME "${sdk_staging}/${sdk}" "${SDK_DIR}/${sdk}")
endforeach()
file(REMOVE_RECURSE "${sdk_staging}")
if(sdk_downloaded)
	file(REMOVE "${sdk_source}")
endif()
file(LOCK "${sdk_lock}" RELEASE)
