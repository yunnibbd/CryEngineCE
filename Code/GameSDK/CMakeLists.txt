option(PROJECT_CRYENGINE_GAMESDK "Build GameSDK sample project" OFF)
if (NOT PROJECT_CRYENGINE_GAMESDK)
	return()
endif()

add_subdirectory(GameDll)
