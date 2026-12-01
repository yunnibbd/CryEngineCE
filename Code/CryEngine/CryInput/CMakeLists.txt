# Note: By default, the include files required are located at C:\Program Files (x86)\SCE\Common\External Tools\libScePad for PC Games
# Copy the \include and \lib folder from there to <ROOT>\Code\SDKs\OrbisPad\include and \lib
if(EXISTS ${SDK_DIR}/OrbisPad)
	set(HAS_ORBISPAD TRUE)	
endif()

start_sources()
sources_platform(ANDROID DURANGO LINUX MACOS ORBIS)
add_sources("CryInput_synergy_uber.cpp"
	PROJECTS CryInput
	SOURCE_GROUP "Synergy"
		"Synergy/SynergyContext.cpp"
		"Synergy/SynergyKeyboard.cpp"
		"Synergy/SynergyMouse.cpp"
		"Synergy/SynergyContext.h"
		"Synergy/SynergyKeyboard.h"
		"Synergy/SynergyMouse.h"
)

sources_platform(DURANGO)
add_sources("CryInput_durango_uber.cpp"
	PROJECTS CryInput
	SOURCE_GROUP "Durango"
		"DurangoInputDevice.cpp"
		"DurangoInputDevice.h"
		"DurangoInput.cpp"
		"DurangoInputKeyboard.cpp"
		"DurangoInput.h"
		"DurangoInputKeyboard.h"
	SOURCE_GROUP "Durango\\\\Kinect"
		"KinectAudioWinRT.h"
		"KinectAudioWinRT.cpp"
		"KinectInputWinRT.h"
		"KinectInputWinRT.cpp"
	SOURCE_GROUP "Kinect"
		"KinectInputNULL.h"
	SOURCE_GROUP "Kinect\\\\Filters"
		"Filters/JointFilter.cpp"
		"Filters/JointFilter.h"
)

sources_platform(ORBIS WINDOWS AND HAS_ORBISPAD)
add_sources("CryInput_orbis_shared_uber.cpp"
	PROJECTS CryInput
	SOURCE_GROUP "Orbis"
		"OrbisPad.cpp"
		"OrbisPad.h"
		"OrbisInputDevice.cpp"
		"OrbisInputDevice.h"
		"OrbisPadWin.cpp"
		"OrbisPadWin.h"
)

sources_platform(ANDROID LINUX MACOS WEB)
add_sources("CryInput_sdl_uber.cpp"
	PROJECTS CryInput
	SOURCE_GROUP "Linux"
		"LinuxInput.cpp"
		"LinuxInput.h"
	SOURCE_GROUP "SDL"
		"SDLPad.cpp"
		"SDLPad.h"
		"SDLMouse.cpp"
		"SDLMouse.h"
		"SDLKeyboard.cpp"
		"SDLKeyboard.h"
)

sources_platform(ORBIS)
add_sources("CryInput_orbis_uber.cpp"
	PROJECTS CryInput
	SOURCE_GROUP "Orbis"
		"OrbisKeyboard.cpp"
		"OrbisKeyboard.h"
		"OrbisInput.cpp"
		"OrbisInput.h"
)

sources_platform(ALL)
add_sources("CryInput_uber.cpp"
	PROJECTS CryInput
	SOURCE_GROUP "EyeTracker"
		"EyeTrackerInput.cpp"
		"EyeTrackerInput.h"
	SOURCE_GROUP "Root"
		"CryInput.cpp"
		"CryInput.h"
		"InputCVars.cpp"
		"InputCVars.h"
		"resource.h"
	SOURCE_GROUP "Shared"
		"BaseInput.cpp"
		"InputDevice.cpp"
		"BaseInput.h"
		"InputDevice.h"
	SOURCE_GROUP "TrackIR"
		"NaturalPointInputNULL.h"
)

add_sources("NoUberFile"
	PROJECTS CryInput
	SOURCE_GROUP "Root"
		"StdAfx.cpp"
		"StdAfx.h"
)

sources_platform(WINDOWS)
add_sources("CryInput_dx_uber.cpp"
	PROJECTS CryInput
	SOURCE_GROUP "DX"
		"XInputDevice.cpp"
		"XInputDevice.h"
		"DXInput.cpp"
		"DXInputDevice.cpp"
		"Keyboard.cpp"
		"Mouse.cpp"
		"DXInput.h"
		"DXInputDevice.h"
		"Keyboard.h"
		"Mouse.h"
)

sources_platform(MACOS)
add_sources("NoUberFile"
	PROJECTS CryInput
	SOURCE_GROUP "SDL"
		"SDLCocoaCursor.mm"
)

end_sources()

CryEngineModule(CryInput PCH "StdAfx.cpp" SOLUTION_FOLDER "CryEngine")

if (DURANGO)
	target_link_libraries( ${THIS_PROJECT} PRIVATE uuid ws2_32 xi)
	target_compile_options(${THIS_PROJECT} PRIVATE /EHsc /ZW)
elseif(MACOS)
	find_library(CRY_INPUT_APPKIT_FRAMEWORK AppKit REQUIRED)
	find_library(CRY_INPUT_COREGRAPHICS_FRAMEWORK CoreGraphics REQUIRED)
	set_source_files_properties("SDLCocoaCursor.mm" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
	target_link_libraries(${THIS_PROJECT} PRIVATE SDL2 "${CRY_INPUT_APPKIT_FRAMEWORK}" "${CRY_INPUT_COREGRAPHICS_FRAMEWORK}")
elseif(APPLE)
	target_include_directories( ${THIS_PROJECT} PRIVATE "${SDK_DIR}/SDL2/include/mac" "${SDK_DIR}/SDL2/include/SDL" "${SDK_DIR}/SDL2/SDL@8112/include" )
elseif(ANDROID)
	target_include_directories( ${THIS_PROJECT} PRIVATE "${SDK_DIR}/SDL2/include/linux" "${SDK_DIR}/SDL2/include/SDL" )
	target_link_libraries(${THIS_PROJECT} PRIVATE SDL2)
elseif(LINUX OR WEB)
	target_link_libraries(${THIS_PROJECT} PRIVATE SDL2)
elseif (WINDOWS)
	target_link_libraries( ${THIS_PROJECT} PRIVATE dinput8 dxguid )
	if(HAS_ORBISPAD)
		target_compile_definitions( ${THIS_PROJECT} PRIVATE -DWANT_ORBISPAD_WIN )
		#TODO: Exclude files from CryInput_orbis_shared_uber.cpp
	endif()
endif()	
if (WINDOWS)
	 target_include_directories( ${THIS_PROJECT} PRIVATE "${SDK_DIR}/OrbisPad/include" )
endif()
if (ORBIS OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
	target_compile_options(${THIS_PROJECT} PRIVATE
		-Wno-parentheses
		-Wno-unknown-pragmas
		-Wno-format
		-Wno-empty-body
		-Wno-unused-private-field
		-Wno-unused-value
		-Wno-multichar
		-Wno-unused-function
	)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	target_compile_options(${THIS_PROJECT} PRIVATE
		-Wno-unused-function
		-Wno-unused-value
		-Wno-sign-compare
		-Wno-ignored-attributes
		-Wno-int-in-bool-context
		-Wno-unused-but-set-variable
		-Wno-misleading-indentation
		-Wno-unknown-pragmas
		-Wno-strict-aliasing
		-Wno-maybe-uninitialized
		-Wno-unused-const-variable
		-Wno-multichar
		-Wno-char-subscripts
		-Wno-parentheses
		-Wno-comment
		-Wno-address
		-Wno-format
		-Wno-switch
	)
endif()
