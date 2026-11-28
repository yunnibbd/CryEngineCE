add_executable(SettingsMgr WIN32 Main.cpp)
target_compile_definitions(SettingsMgr PRIVATE NOT_USE_CRY_MEMORY_MANAGER FORCE_STANDARD_ASSERT CRY_ENABLE_RC_HELPER)
target_include_directories(SettingsMgr PRIVATE "${CRYENGINE_DIR}/Code/CryEngine/CryCommon")
target_link_libraries(SettingsMgr PRIVATE advapi32 ole32 shell32 shlwapi user32)
set_target_properties(SettingsMgr PROPERTIES
	FOLDER "Tools"
	RUNTIME_OUTPUT_DIRECTORY "${CRYENGINE_DIR}/Tools/$<0:>"
)
