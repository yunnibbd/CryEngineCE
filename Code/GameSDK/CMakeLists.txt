option(PROJECT_CRYENGINE_GAMESDK "Build GameSDK sample project" OFF)
if (NOT PROJECT_CRYENGINE_GAMESDK)
	return()
endif()

if (OPTION_ENGINE AND NOT PROJECT_BUILD AND NOT OPTION_GAMESDK_MIGRATION)
	message(FATAL_ERROR
		"The in-tree GameSDK target may only be enabled with "
		"-DOPTION_GAMESDK_MIGRATION=ON until its CryFairyGUI migration is complete.")
endif()

add_subdirectory(GameDll)
