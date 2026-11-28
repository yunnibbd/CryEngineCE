start_sources()
sources_platform(ALL)
add_sources("CryAudioImpl_uber_0.cpp"
	SOURCE_GROUP "Header Files"
		"Common.h"
		"CVars.h"
		"Event.h"
		"EventInstance.h"
		"GlobalData.h"
		"Impl.h"
		"Listener.h"
		"Object.h"
		"resource.h"
	SOURCE_GROUP "Source Files"
		"Common.cpp"
		"CryAudioImpl.cpp"
		"CVars.cpp"
		"Event.cpp"
		"EventInstance.cpp"
		"Impl.cpp"
		"Listener.cpp"
		"Object.cpp"
)

add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"stdafx.cpp"
		"stdafx.h"
)

end_sources()

if(AUDIO_PORTAUDIO)
	CryEngineModule(CryAudioImplPortAudio FORCE_SHARED_WIN PCH "stdafx.cpp" SOLUTION_FOLDER "CryEngine/Audio/Implementations")
	target_compile_definitions(${THIS_PROJECT} PRIVATE $<$<NOT:$<CONFIG:Release>>:CRY_AUDIO_IMPL_PORTAUDIO_USE_DEBUG_CODE>)
	target_include_directories( ${THIS_PROJECT} PRIVATE ../../Common)
	target_link_libraries(${THIS_PROJECT} PRIVATE libsndfile PortAudio)
	copy_portaudio()
else()
	CryFileContainer(CryAudioImplPortAudio SOLUTION_FOLDER "CryEngine/Audio/Implementations")
endif()

