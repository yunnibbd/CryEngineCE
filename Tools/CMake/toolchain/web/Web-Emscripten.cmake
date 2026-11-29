include_guard(GLOBAL)

set(CRY_EMSCRIPTEN_ROOT "$ENV{EMSDK}/upstream/emscripten" CACHE PATH "Emscripten compiler directory")
set(emscripten_toolchain "${CRY_EMSCRIPTEN_ROOT}/cmake/Modules/Platform/Emscripten.cmake")
if(NOT EXISTS "${emscripten_toolchain}")
	message(FATAL_ERROR "Set CRY_EMSCRIPTEN_ROOT to the Emscripten SDK's upstream/emscripten directory.")
endif()

# Keep protected calls (including nested Lua calls) on the Wasm stack so JSPI can suspend them.
set(EMSCRIPTEN_SYSTEM_PROCESSOR wasm64)
string(APPEND CMAKE_C_FLAGS_INIT " -sMEMORY64=1 -sSUPPORT_LONGJMP=wasm")
string(APPEND CMAKE_CXX_FLAGS_INIT " -sMEMORY64=1 -fwasm-exceptions")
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
