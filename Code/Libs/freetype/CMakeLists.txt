if(WEB)
	add_library(freetype INTERFACE)
	target_compile_options(freetype INTERFACE "--use-port=freetype")
	target_link_options(freetype INTERFACE "--use-port=freetype")
	return()
endif()

start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Configuration"
		"cry_ftoption.h"
		"cry_ftmodule.h"
	SOURCE_GROUP "Root"
		"${SDK_DIR}/freetype/src/autofit/autofit.c"
		"${SDK_DIR}/freetype/src/base/ftbase.c"
		"${SDK_DIR}/freetype/src/base/ftbbox.c"
		"${SDK_DIR}/freetype/src/base/ftbitmap.c"
		"${SDK_DIR}/freetype/src/base/ftglyph.c"
		"${SDK_DIR}/freetype/src/base/ftinit.c"
		"${SDK_DIR}/freetype/src/base/ftmm.c"
		"${SDK_DIR}/freetype/src/base/ftsystem.c"
		"${SDK_DIR}/freetype/src/base/ftwinfnt.c"
		"${SDK_DIR}/freetype/src/cache/ftcache.c"
		"${SDK_DIR}/freetype/src/psaux/psaux.c"
		"${SDK_DIR}/freetype/src/pshinter/pshinter.c"
		"${SDK_DIR}/freetype/src/raster/raster.c"
		"${SDK_DIR}/freetype/src/sfnt/sfnt.c"
		"${SDK_DIR}/freetype/src/smooth/smooth.c"
		"${SDK_DIR}/freetype/src/truetype/truetype.c"
		"${SDK_DIR}/freetype/src/winfonts/winfnt.c"
)

end_sources()

CryEngineStaticModule(freetype SOLUTION_FOLDER "Libs")
target_include_directories(${THIS_PROJECT} PUBLIC "${SDK_DIR}/freetype/include")
target_compile_definitions(${THIS_PROJECT} PRIVATE -DFT_CONFIG_OPTIONS_H="cry_ftoption.h" -DFT_CONFIG_MODULES_H="cry_ftmodule.h" -DFT2_BUILD_LIBRARY)
if (ORBIS OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
	target_compile_options(${THIS_PROJECT} PRIVATE
		-Wno-unused-function
	)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	target_compile_options(${THIS_PROJECT} PRIVATE
		-Wno-unused-function
		-Wno-stringop-overflow
		-Wno-maybe-uninitialized
	)
endif()
