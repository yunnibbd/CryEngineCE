start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"${SDK_DIR}/sheenbidi/Source/SheenBidi.c"
)

end_sources()

CryEngineStaticModule(sheenbidi SOLUTION_FOLDER "Libs")
target_include_directories(${THIS_PROJECT}
	PUBLIC
		"${SDK_DIR}/sheenbidi/Headers"
	PRIVATE
		"${SDK_DIR}/sheenbidi/Source"
)
target_compile_definitions(${THIS_PROJECT} PRIVATE SB_CONFIG_UNITY)

# SheenBidi is independently maintained third-party C code. Keep the engine's
# warning policy strict for our code without treating upstream diagnostics as
# CryEngine build failures.
if(MSVC)
	target_compile_options(${THIS_PROJECT} PRIVATE /w)
else()
	target_compile_options(${THIS_PROJECT} PRIVATE -w)
endif()
