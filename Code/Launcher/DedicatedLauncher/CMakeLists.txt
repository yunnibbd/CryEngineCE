start_sources()
sources_platform(WINDOWS)
add_sources("NoUberFile"
	SOURCE_GROUP "Header Files"
		"StdAfx.h"
	SOURCE_GROUP "Resource Files"
		"resource.h"
	SOURCE_GROUP "Source Files"
		"Main.cpp"
)

end_sources()

if(WINDOWS)
	CryDedicatedServer(DedicatedLauncher SOLUTION_FOLDER "Launcher")
	target_link_libraries( ${THIS_PROJECT} PRIVATE Shell32)
else()
	CryFileContainer(DedicatedLauncher SOLUTION_FOLDER "Launcher")
endif()
