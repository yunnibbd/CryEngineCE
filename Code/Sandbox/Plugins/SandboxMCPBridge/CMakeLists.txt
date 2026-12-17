start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Root"
		"SandboxMCPBridge.cpp"
)
end_sources()

CryEditorPlugin(SandboxMCPBridge SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)
target_link_libraries(${THIS_PROJECT} PRIVATE Sandbox)
use_qt_modules(Network)
