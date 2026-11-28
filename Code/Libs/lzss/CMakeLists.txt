start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"${SDK_DIR}/lzss/lzss.cpp"
		"${SDK_DIR}/lzss/LZSS.H"
)

end_sources()

CryEngineStaticModule(lzss SOLUTION_FOLDER "Libs")
target_include_directories(${THIS_PROJECT} INTERFACE "${SDK_DIR}")
