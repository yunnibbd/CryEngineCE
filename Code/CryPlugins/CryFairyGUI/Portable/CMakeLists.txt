cmake_minimum_required(VERSION 3.16)

project(FairyGUIPortableRuntimeTests LANGUAGES C CXX)

option(FAIRYGUI_PORTABLE_SANITIZERS
	"Instrument the portable Format/Runtime and Unit target with sanitizers" OFF)
option(FAIRYGUI_PORTABLE_FUZZ
	"Build the portable FUI package libFuzzer target (Clang only)" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(FAIRYGUI_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
get_filename_component(REPOSITORY_ROOT "${FAIRYGUI_ROOT}/../../.." ABSOLUTE)
set(FORMAT_ROOT "${FAIRYGUI_ROOT}/Format")
set(RUNTIME_ROOT "${FAIRYGUI_ROOT}/Runtime")
set(TEST_ROOT "${FAIRYGUI_ROOT}/Tests")

if(FAIRYGUI_PORTABLE_SANITIZERS)
	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
		message(FATAL_ERROR "FAIRYGUI_PORTABLE_SANITIZERS requires Clang or GCC")
	endif()
	if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
		# clang-cl currently provides AddressSanitizer on Windows. UndefinedBehavior
		# Sanitizer remains part of the GNU-style Linux/macOS gate.
		add_compile_options(/fsanitize=address /Oy-)
		execute_process(
			COMMAND "${CMAKE_CXX_COMPILER}" --print-resource-dir
			OUTPUT_VARIABLE FAIRYGUI_CLANG_RESOURCE_DIR
			OUTPUT_STRIP_TRAILING_WHITESPACE
			RESULT_VARIABLE FAIRYGUI_CLANG_RESOURCE_RESULT)
		if(NOT FAIRYGUI_CLANG_RESOURCE_RESULT EQUAL 0 OR
			FAIRYGUI_CLANG_RESOURCE_DIR STREQUAL "")
			message(FATAL_ERROR
				"Unable to discover the clang-cl compiler-rt resource directory")
		endif()
		set(FAIRYGUI_CLANG_RUNTIME_DIR
			"${FAIRYGUI_CLANG_RESOURCE_DIR}/lib/windows")
		set(FAIRYGUI_ASAN_LIBRARY
			"${FAIRYGUI_CLANG_RUNTIME_DIR}/clang_rt.asan_dynamic-x86_64.lib")
		set(FAIRYGUI_ASAN_DYNAMIC_THUNK_LIBRARY
			"${FAIRYGUI_CLANG_RUNTIME_DIR}/clang_rt.asan_dynamic_runtime_thunk-x86_64.lib")
		set(FAIRYGUI_ASAN_STATIC_THUNK_LIBRARY
			"${FAIRYGUI_CLANG_RUNTIME_DIR}/clang_rt.asan_static_runtime_thunk-x86_64.lib")
		set(FAIRYGUI_ASAN_RUNTIME
			"${FAIRYGUI_CLANG_RUNTIME_DIR}/clang_rt.asan_dynamic-x86_64.dll")
		foreach(runtime_file IN ITEMS
			"${FAIRYGUI_ASAN_LIBRARY}"
			"${FAIRYGUI_ASAN_DYNAMIC_THUNK_LIBRARY}"
			"${FAIRYGUI_ASAN_STATIC_THUNK_LIBRARY}"
			"${FAIRYGUI_ASAN_RUNTIME}")
			if(NOT EXISTS "${runtime_file}")
				message(FATAL_ERROR "Required clang-cl AddressSanitizer runtime is missing: ${runtime_file}")
			endif()
		endforeach()
	else()
		add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
		add_link_options(-fsanitize=address,undefined)
		if(WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
			execute_process(
				COMMAND "${CMAKE_CXX_COMPILER}" --print-resource-dir
				OUTPUT_VARIABLE FAIRYGUI_CLANG_RESOURCE_DIR
				OUTPUT_STRIP_TRAILING_WHITESPACE
				RESULT_VARIABLE FAIRYGUI_CLANG_RESOURCE_RESULT)
			if(NOT FAIRYGUI_CLANG_RESOURCE_RESULT EQUAL 0 OR
				FAIRYGUI_CLANG_RESOURCE_DIR STREQUAL "")
				message(FATAL_ERROR
					"Unable to discover the Clang compiler-rt resource directory")
			endif()
			set(FAIRYGUI_ASAN_RUNTIME
				"${FAIRYGUI_CLANG_RESOURCE_DIR}/lib/windows/clang_rt.asan_dynamic-x86_64.dll")
			if(NOT EXISTS "${FAIRYGUI_ASAN_RUNTIME}")
				message(FATAL_ERROR
					"Required Clang AddressSanitizer runtime is missing: ${FAIRYGUI_ASAN_RUNTIME}")
			endif()
		endif()
	endif()
endif()

function(fairygui_enable_windows_asan target)
	if(FAIRYGUI_PORTABLE_SANITIZERS AND WIN32)
		if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
			target_link_libraries(${target} PRIVATE "${FAIRYGUI_ASAN_LIBRARY}")
			if(ARGC GREATER 1 AND ARGV1 STREQUAL "STATIC_CRT")
				target_link_options(${target} PRIVATE
					"/WHOLEARCHIVE:${FAIRYGUI_ASAN_STATIC_THUNK_LIBRARY}")
			else()
				target_link_options(${target} PRIVATE
					"/INCLUDE:__asan_seh_interceptor"
					"/WHOLEARCHIVE:${FAIRYGUI_ASAN_DYNAMIC_THUNK_LIBRARY}")
			endif()
		endif()
		add_custom_command(TARGET ${target} POST_BUILD
			COMMAND "${CMAKE_COMMAND}" -E copy_if_different
				"${FAIRYGUI_ASAN_RUNTIME}" "$<TARGET_FILE_DIR:${target}>")
	endif()
endfunction()

# This project deliberately avoids CryEngine's platform macros. It provides a
# small GNU/Clang compilation surface for the platform-neutral Format and
# Runtime layers, so compiler portability can be checked before a full engine
# toolchain is available on a new host.
file(GLOB FAIRYGUI_FORMAT_SOURCES CONFIGURE_DEPENDS "${FORMAT_ROOT}/*.cpp")
file(GLOB_RECURSE FAIRYGUI_RUNTIME_SOURCES CONFIGURE_DEPENDS "${RUNTIME_ROOT}/*.cpp")

add_library(FairyGUIFormatPortable STATIC ${FAIRYGUI_FORMAT_SOURCES})
target_include_directories(FairyGUIFormatPortable PUBLIC "${FORMAT_ROOT}")
target_compile_definitions(FairyGUIFormatPortable PRIVATE FAIRYGUI_FORMAT_BUILD)

add_library(SheenBidiPortable STATIC
	"${REPOSITORY_ROOT}/Code/SDKs/sheenbidi/Source/SheenBidi.c")
target_include_directories(SheenBidiPortable
	PUBLIC "${REPOSITORY_ROOT}/Code/SDKs/sheenbidi/Headers"
	PRIVATE "${REPOSITORY_ROOT}/Code/SDKs/sheenbidi/Source")
target_compile_definitions(SheenBidiPortable PRIVATE SB_CONFIG_UNITY)
if(MSVC)
	target_compile_options(SheenBidiPortable PRIVATE /w)
else()
	target_compile_options(SheenBidiPortable PRIVATE -w)
endif()

add_library(FairyGUIRuntimePortable STATIC ${FAIRYGUI_RUNTIME_SOURCES})
target_include_directories(FairyGUIRuntimePortable PUBLIC
	"${RUNTIME_ROOT}"
	"${FAIRYGUI_ROOT}"
	"${FAIRYGUI_ROOT}/Interface")
target_link_libraries(FairyGUIRuntimePortable
	PUBLIC FairyGUIFormatPortable
	PRIVATE SheenBidiPortable)

set(FAIRYGUI_PORTABLE_TEST_SOURCES
	"${TEST_ROOT}/Unit/ByteBufferTests.cpp"
	"${TEST_ROOT}/Unit/GoldenMatrixTests.cpp"
	"${TEST_ROOT}/Unit/GoldenRenderTests.cpp"
	"${TEST_ROOT}/Unit/LifecycleStressTests.cpp"
	"${TEST_ROOT}/Unit/PackageCorruptionTests.cpp"
	"${TEST_ROOT}/Unit/PackageParserTests.cpp"
	"${TEST_ROOT}/Unit/PerformanceTests.cpp"
	"${TEST_ROOT}/Unit/ResourceLifecycleTests.cpp"
	"${TEST_ROOT}/Unit/RuntimeCoreTests.cpp"
	"${TEST_ROOT}/Unit/TestAssets.cpp"
	"${TEST_ROOT}/Unit/TestHarness.cpp"
	"${TEST_ROOT}/Unit/VisualComparisonTests.cpp"
	"${FAIRYGUI_ROOT}/Tools/ScreenshotComparator/ScreenshotComparison.cpp")

add_executable(FairyGUIPortableUnitTest ${FAIRYGUI_PORTABLE_TEST_SOURCES})
target_compile_definitions(FairyGUIPortableUnitTest PRIVATE
	NOT_USE_CRY_MEMORY_MANAGER
	FORCE_STANDARD_ASSERT
	FAIRYGUI_TEST_SOURCE_DIR="${TEST_ROOT}")
if(FAIRYGUI_PORTABLE_SANITIZERS AND WIN32 AND
	NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
	# The GNU-style clang driver links compiler-rt's global allocation
	# interceptors directly. The portable performance tracker must not define
	# another global new/delete family in that configuration.
	target_compile_definitions(FairyGUIPortableUnitTest PRIVATE
		FAIRYGUI_TEST_DISABLE_GLOBAL_ALLOCATION_TRACKER)
endif()
target_include_directories(FairyGUIPortableUnitTest PRIVATE
	"${FAIRYGUI_ROOT}"
	"${FORMAT_ROOT}"
	"${RUNTIME_ROOT}"
	"${TEST_ROOT}/Unit")
target_link_libraries(FairyGUIPortableUnitTest PRIVATE
	FairyGUIFormatPortable FairyGUIRuntimePortable)
fairygui_enable_windows_asan(FairyGUIPortableUnitTest)

enable_testing()
add_test(NAME FairyGUIPortableUnitTest COMMAND FairyGUIPortableUnitTest)
set_tests_properties(FairyGUIPortableUnitTest PROPERTIES TIMEOUT 120)

if(FAIRYGUI_PORTABLE_FUZZ)
	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "FAIRYGUI_PORTABLE_FUZZ requires Clang with libFuzzer")
	endif()
	if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" AND
		NOT FAIRYGUI_PORTABLE_SANITIZERS)
		message(FATAL_ERROR
			"clang-cl fuzzing requires FAIRYGUI_PORTABLE_SANITIZERS=ON")
	endif()
	add_library(FairyGUIFormatFuzzPortable STATIC ${FAIRYGUI_FORMAT_SOURCES})
	set_property(TARGET FairyGUIFormatFuzzPortable PROPERTY
		MSVC_RUNTIME_LIBRARY "MultiThreaded")
	target_include_directories(FairyGUIFormatFuzzPortable PUBLIC "${FORMAT_ROOT}")
	target_compile_definitions(FairyGUIFormatFuzzPortable PRIVATE
		FAIRYGUI_FORMAT_BUILD
		_DISABLE_STRING_ANNOTATION
		_DISABLE_VECTOR_ANNOTATION)
	target_compile_options(FairyGUIFormatFuzzPortable PRIVATE -fsanitize=fuzzer-no-link)

	add_executable(FairyGUIPortableFuzzer
		"${TEST_ROOT}/Fuzz/FuiPackageFuzzer.cpp")
	set_property(TARGET FairyGUIPortableFuzzer PROPERTY
		MSVC_RUNTIME_LIBRARY "MultiThreaded")
	target_include_directories(FairyGUIPortableFuzzer PRIVATE "${FAIRYGUI_ROOT}")
	target_compile_definitions(FairyGUIPortableFuzzer PRIVATE
		_DISABLE_STRING_ANNOTATION
		_DISABLE_VECTOR_ANNOTATION)
	target_link_libraries(FairyGUIPortableFuzzer PRIVATE FairyGUIFormatFuzzPortable)
	target_compile_options(FairyGUIPortableFuzzer PRIVATE -fsanitize=fuzzer-no-link)
	if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
		target_link_libraries(FairyGUIPortableFuzzer PRIVATE
			"${FAIRYGUI_CLANG_RUNTIME_DIR}/clang_rt.fuzzer-x86_64.lib")
		fairygui_enable_windows_asan(FairyGUIPortableFuzzer STATIC_CRT)
	else()
		target_compile_options(FairyGUIPortableFuzzer PRIVATE -fsanitize=fuzzer)
		target_link_options(FairyGUIPortableFuzzer PRIVATE -fsanitize=fuzzer)
	endif()
endif()
