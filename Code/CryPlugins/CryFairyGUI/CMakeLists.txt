if(OPTION_FAIRYGUI_SANITIZERS)
	if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
		add_compile_options(-fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer)
		add_link_options(-fsanitize=address -fsanitize=undefined)
	else()
		message(FATAL_ERROR "OPTION_FAIRYGUI_SANITIZERS requires Clang or GCC")
	endif()
endif()

add_subdirectory(Format)
add_subdirectory(Runtime)

if(OPTION_FAIRYGUI AND OPTION_ENGINE)
	add_subdirectory(Module)
endif()

if(OPTION_FAIRYGUI_TESTS)
	add_subdirectory(Tests)
endif()

if(OPTION_FAIRYGUI_FUZZ)
	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR MSVC)
		message(FATAL_ERROR "OPTION_FAIRYGUI_FUZZ requires the GNU-style Clang driver with libFuzzer support")
	endif()
	# Instrument the parser library itself. Sanitizing only the fuzzer entry point
	# would miss most bounds and undefined-behavior failures inside FairyGUIFormat.
	target_compile_options(FairyGUIFormat PRIVATE
		-fsanitize=fuzzer-no-link,address,undefined
		-fno-omit-frame-pointer)
	add_executable(FairyGUIFuiFuzzer Tests/Fuzz/FuiPackageFuzzer.cpp)
	target_include_directories(FairyGUIFuiFuzzer PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}"
		"${CMAKE_CURRENT_SOURCE_DIR}/Format")
	target_link_libraries(FairyGUIFuiFuzzer PRIVATE FairyGUIFormat)
	target_compile_options(FairyGUIFuiFuzzer PRIVATE -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer)
	target_link_options(FairyGUIFuiFuzzer PRIVATE -fsanitize=fuzzer,address,undefined)
	set_target_properties(FairyGUIFuiFuzzer PROPERTIES FOLDER "CryPlugins/FairyGUI/Tests")
endif()

if(OPTION_FAIRYGUI_TOOLS)
	add_subdirectory(Tools/PackageValidator)
	add_subdirectory(Tools/ScreenshotComparator)
endif()
