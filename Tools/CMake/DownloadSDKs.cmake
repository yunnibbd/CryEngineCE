if(EXISTS "${CRYENGINE_DIR}/Tools/branch_bootstrap/bootstrap.exe" OR
   (PROJECT_BUILD AND NOT OPTION_ENGINE) OR IS_DIRECTORY "${SDK_DIR}")
	return()
endif()

set(sdk_archive "CRYENGINE_v5.7.0_SDKs.zip")
set(sdk_source "${CRYENGINE_DIR}/${sdk_archive}")
if(NOT EXISTS "${sdk_source}")
	set(sdk_source "${CMAKE_CURRENT_BINARY_DIR}/${sdk_archive}")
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

set(native_sdks
	Alembic Audio BigDigits Brofiler CrashRpt DXC Detours LibTomCrypt LibTomMath Lua
	OSVR OculusSDK OpenVR Python Qt SDL2 SDL_mixer TangentBasisComputation VulkanSDK
	XT_13_4 astc-encoder boost curl expat-2.1.0 freetype hdf5 ilmbase jpeg jsmn
	libHttpClient libstrophe lz4 lzma lzss md5 ncurses netgen png16 qpOASES
	speex-1.0.5 spirv-cross squish-ccr tiff-4.0.4 zlib-1.2.11
)

get_filename_component(sdk_parent "${SDK_DIR}" DIRECTORY)
string(RANDOM LENGTH 10 sdk_stage_id)
set(sdk_staging "${sdk_parent}/native-sdks-${sdk_stage_id}")
file(MAKE_DIRECTORY "${sdk_staging}")
message(STATUS "Extracting native SDKs")
execute_process(
	COMMAND "${CMAKE_COMMAND}" -E tar xf "${sdk_source}" ${native_sdks}
	WORKING_DIRECTORY "${sdk_staging}"
	RESULT_VARIABLE extract_code
)
if(NOT extract_code EQUAL 0)
	message(FATAL_ERROR "Could not extract native SDKs from ${sdk_source}")
endif()
file(RENAME "${sdk_staging}" "${SDK_DIR}")
if(sdk_source STREQUAL "${CMAKE_CURRENT_BINARY_DIR}/${sdk_archive}")
	file(REMOVE "${sdk_source}")
endif()
