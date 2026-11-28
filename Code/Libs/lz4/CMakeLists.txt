start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"${SDK_DIR}/lz4/lib/lz4.c"
		"${SDK_DIR}/lz4/lib/lz4.h"
		"${SDK_DIR}/lz4/lib/lz4frame.c"
		"${SDK_DIR}/lz4/lib/lz4frame.h"
		"${SDK_DIR}/lz4/lib/lz4frame_static.h"
		"${SDK_DIR}/lz4/lib/lz4hc.c"
		"${SDK_DIR}/lz4/lib/lz4hc.h"
		"${SDK_DIR}/lz4/lib/xxhash.c"
		"${SDK_DIR}/lz4/lib/xxhash.h"
)

end_sources()

CryEngineStaticModule(lz4 SOLUTION_FOLDER "Libs")
target_include_directories(${THIS_PROJECT} INTERFACE "${SDK_DIR}/lz4/lib" )
