start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"${SDK_DIR}/harfbuzz/src/harfbuzz.cc"
)

end_sources()

CryEngineStaticModule(harfbuzz SOLUTION_FOLDER "Libs")
target_include_directories(${THIS_PROJECT}
	PUBLIC
		"${SDK_DIR}/harfbuzz/src"
)
target_compile_definitions(${THIS_PROJECT}
	PRIVATE
		HAVE_FREETYPE
		HB_NO_PRAGMA_GCC_DIAGNOSTIC
)
target_link_libraries(${THIS_PROJECT} PRIVATE freetype)

# HarfBuzz is an independently maintained third-party library.  Keep engine
# warning policy strict for our code without turning upstream diagnostics into
# CryEngine build breaks.
if(MSVC)
	target_compile_options(${THIS_PROJECT} PRIVATE /w)
else()
	target_compile_options(${THIS_PROJECT} PRIVATE -w)
endif()
