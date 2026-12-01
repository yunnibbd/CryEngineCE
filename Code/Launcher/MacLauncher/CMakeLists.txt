start_sources()
sources_platform(MACOS)
add_sources("NoUberFile"
	PROJECTS MacLauncher
	SOURCE_GROUP "Header Files"
		"StdAfx.h"
	SOURCE_GROUP "Source Files"
		"Main.cpp"
)
end_sources()

CryLauncher(MacLauncher SOLUTION_FOLDER "Launcher")
# The launcher locates and loads CrySystem before using the engine allocator.
target_compile_definitions(MacLauncher PRIVATE NOT_USE_CRY_MEMORY_MANAGER)
target_include_directories(MacLauncher PRIVATE
	"${CRYENGINE_DIR}/Code/CryEngine/CryCommon"
	"${CRYENGINE_DIR}/Code/CryEngine/CryCommon/3rdParty"
)
