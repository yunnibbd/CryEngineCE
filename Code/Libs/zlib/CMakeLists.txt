start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"${SDK_DIR}/zlib-1.2.11/adler32.c"
		"${SDK_DIR}/zlib-1.2.11/compress.c"
		"${SDK_DIR}/zlib-1.2.11/crc32.c"
		"${SDK_DIR}/zlib-1.2.11/crc32.h"
		"${SDK_DIR}/zlib-1.2.11/deflate.c"
		"${SDK_DIR}/zlib-1.2.11/deflate.h"
		"${SDK_DIR}/zlib-1.2.11/gzclose.c"
		"${SDK_DIR}/zlib-1.2.11/gzguts.h"
		"${SDK_DIR}/zlib-1.2.11/gzlib.c"
		"${SDK_DIR}/zlib-1.2.11/gzread.c"
		"${SDK_DIR}/zlib-1.2.11/gzwrite.c"
		"${SDK_DIR}/zlib-1.2.11/infback.c"
		"${SDK_DIR}/zlib-1.2.11/inffast.c"
		"${SDK_DIR}/zlib-1.2.11/inffast.h"
		"${SDK_DIR}/zlib-1.2.11/inffixed.h"
		"${SDK_DIR}/zlib-1.2.11/inflate.c"
		"${SDK_DIR}/zlib-1.2.11/inflate.h"
		"${SDK_DIR}/zlib-1.2.11/inftrees.c"
		"${SDK_DIR}/zlib-1.2.11/inftrees.h"
		"${SDK_DIR}/zlib-1.2.11/trees.c"
		"${SDK_DIR}/zlib-1.2.11/trees.h"
		"${SDK_DIR}/zlib-1.2.11/uncompr.c"
		"${SDK_DIR}/zlib-1.2.11/zconf.h"
		"${SDK_DIR}/zlib-1.2.11/zlib.h"
		"${SDK_DIR}/zlib-1.2.11/zutil.c"
		"${SDK_DIR}/zlib-1.2.11/zutil.h"
)

end_sources()

CryEngineStaticModule(zlib SOLUTION_FOLDER "Libs")

if (WINDOWS OR DURANGO)
target_compile_definitions(${THIS_PROJECT} PRIVATE -D_CRT_NONSTDC_NO_DEPRECATE -D_CRT_SECURE_NO_WARNINGS)
endif()

if (ORBIS OR DARWIN OR MACOS OR LINUX OR ANDROID OR WEB)
	target_compile_definitions(${THIS_PROJECT} PRIVATE -DHAVE_UNISTD_H)
	target_compile_options(${THIS_PROJECT} PRIVATE -w)
endif()
if(MACOS)
	# zlib 1.2.11's classic Mac branch supplies a stub when fdopen is not a macro.
	target_compile_definitions(${THIS_PROJECT} PRIVATE fdopen=fdopen)
endif()
target_include_directories(${THIS_PROJECT} PUBLIC "${SDK_DIR}/zlib-1.2.11")
