find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_library(android_cxx_runtime NAMES c++_shared REQUIRED)

set(CRY_ANDROID_PROJECT "${PROJECT_DIR}/Game.cryproject" CACHE FILEPATH "Project to include in the Android APK")
set(CRY_ANDROID_GAME_PLUGIN "" CACHE STRING "Override the game plug-in factory name for the Android APK")
set(CRY_ANDROID_SHADER_CACHE "" CACHE FILEPATH "Cooked Vulkan shader cache for Android")
set(CRY_ANDROID_PACKAGE_ARGS)
if(CRY_ANDROID_GAME_PLUGIN)
	list(APPEND CRY_ANDROID_PACKAGE_ARGS --game-plugin "${CRY_ANDROID_GAME_PLUGIN}")
endif()
if(CRY_ANDROID_SHADER_CACHE)
	list(APPEND CRY_ANDROID_PACKAGE_ARGS --shader-cache "${CRY_ANDROID_SHADER_CACHE}")
endif()

add_custom_target(AndroidPackage
	COMMAND "${Python3_EXECUTABLE}" "${CRYENGINE_DIR}/Tools/CryVersionSelector/android_package.py"
		--engine "${CRYENGINE_DIR}"
		--project "${CRY_ANDROID_PROJECT}"
		--output "${CMAKE_BINARY_DIR}/AndroidPackage"
		--ndk "${CRY_ANDROID_NDK}"
		--abi "${ANDROID_ABI}"
		--library "$<TARGET_FILE:AndroidLauncher>"
		--library "$<TARGET_FILE:SDL2>"
		--library "$<TARGET_FILE:SDLExt>"
		--library "${android_cxx_runtime}"
		${CRY_ANDROID_PACKAGE_ARGS}
	DEPENDS AndroidLauncher SDL2 SDLExt
	USES_TERMINAL
	VERBATIM
)
set_solution_folder("Launcher" AndroidPackage)
