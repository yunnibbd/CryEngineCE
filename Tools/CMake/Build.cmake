include_guard(GLOBAL)
# Header guard to avoid duplicate execution when configuring (template) projects with OPTION_ENGINE
# Templates include Configure.cmake and add_subdirectory(${CRYENGINE_DIR}) which also includes Configure.cmake
# Templates do need Configure.cmake to set up some defines.
# In order to not have duplicate add_subdirectory calls (which causes errors), we need an include guard here.

if(OPTION_ENGINE OR OPTION_SHADERCACHEGEN OR OPTION_SANDBOX OR OPTION_PAKTOOLS OR OPTION_DOXYGEN_EXAMPLES)
	# Add custom project with just listing of cmake files
	add_subdirectory("${TOOLS_CMAKE_DIR}")

	# Order currently matters for Engine, Games and Launchers
	# 1. CryEngine
	include ("${TOOLS_CMAKE_DIR}/BuildEngine.cmake")
endif()

# Sandbox Editor
if (OPTION_SANDBOX AND OPTION_STATIC_LINKING)
	message(STATUS "Disabling Sandbox - requires dynamic linking")
	set(OPTION_SANDBOX OFF)
endif()

if (OPTION_SANDBOX AND WINDOWS)
	set(QT_DEPLOY_ROOT "${SDK_DIR}/Qt/5.12.3_pyside2")
	set(QT_DIR "${QT_DEPLOY_ROOT}/Qt")
	set(Qt5_DIR "${QT_DIR}")

	find_package(Qt5 COMPONENTS Core Gui OpenGL Widgets REQUIRED PATHS "${QT_DIR}" NO_DEFAULT_PATH)

	set(QT_DIR "${QT_DIR}" CACHE INTERNAL "QT directory" FORCE)
	set(Qt5_DIR "${Qt5_DIR}" CACHE INTERNAL "QT directory" FORCE)

	set_property(GLOBAL PROPERTY AUTOGEN_TARGETS_FOLDER  "${VS_FOLDER_PREFIX}/Sandbox/AUTOGEN")

	message(STATUS "Include Sandbox Editor")
	include ("${TOOLS_CMAKE_DIR}/BuildSandbox.cmake")
endif()
	
# Keep GameSDK opt-in during its FairyGUI migration.
if(OPTION_ENGINE AND NOT PROJECT_BUILD)
	option(OPTION_GAMESDK_MIGRATION
		"Build GameSDK while migrating its legacy UI to CryFairyGUI"
		OFF)
	if(DEFINED OPTION_LEGACY_GAMESDK AND OPTION_LEGACY_GAMESDK)
		message(FATAL_ERROR
			"OPTION_LEGACY_GAMESDK has been replaced by OPTION_GAMESDK_MIGRATION. "
			"Regenerate the build directory with -DOPTION_GAMESDK_MIGRATION=ON.")
	endif()
	if(OPTION_GAMESDK_MIGRATION)
		set(PROJECT_CRYENGINE_GAMESDK ON CACHE BOOL
			"Build GameSDK sample project for the CryFairyGUI migration" FORCE)
	elseif(DEFINED PROJECT_CRYENGINE_GAMESDK AND PROJECT_CRYENGINE_GAMESDK)
		message(FATAL_ERROR
			"GameSDK is intentionally excluded from normal engine builds while its UI is being "
			"migrated. Use -DOPTION_GAMESDK_MIGRATION=ON instead of setting "
			"PROJECT_CRYENGINE_GAMESDK directly.")
	else()
		set(PROJECT_CRYENGINE_GAMESDK OFF CACHE BOOL
			"Build GameSDK sample project for the CryFairyGUI migration" FORCE)
	endif()
	# 2. Games
	add_subdirectories_glob("Code/Game*")
endif()
	
# 3. Extensions (deprecated / legacy)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Code/CryExtensions")
	add_subdirectory(Code/CryExtensions)
endif()

if(OPTION_ENGINE)
	# 4. Plug-ins
	add_subdirectory(Code/CryPlugins)
endif()

# 5. Launchers
include ("${TOOLS_CMAKE_DIR}/BuildLaunchers.cmake")

if (OPTION_CRYMONO)
	add_subdirectory(Code/CryManaged)
endif()

macro(generate_crytest_targets target_name using_runner_target_name)
	add_custom_target(${target_name})
	set_target_properties(${target_name} PROPERTIES EXCLUDE_FROM_ALL TRUE)
	set_target_properties(${target_name} PROPERTIES EXCLUDE_FROM_DEFAULT_BUILD TRUE)
	set_property(TARGET ${target_name} PROPERTY FOLDER "_TEST_")
	get_property(runner TARGET ${using_runner_target_name} PROPERTY OUTPUT_NAME )
	if(NOT runner)
		set(runner ${using_runner_target_name})
	endif()
	#message("WindowsLauncherExe = ${WindowsLauncherExe}")
	file( WRITE "${CMAKE_CURRENT_BINARY_DIR}/${target_name}.vcxproj.user" 
	"<?xml version=\"1.0\" encoding=\"utf-8\"?>
	<Project ToolsVersion=\"14.0\" xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">
			<PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|x64'\">
				<LocalDebuggerCommand>${OUTPUT_DIRECTORY}/${runner}.exe</LocalDebuggerCommand>
				<LocalDebuggerWorkingDirectory>${OUTPUT_DIRECTORY}</LocalDebuggerWorkingDirectory>
				<LocalDebuggerCommandArguments>-run_crytest -crytest_open_report</LocalDebuggerCommandArguments>
				<DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>
			</PropertyGroup>
			<PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Profile|x64'\">
				<LocalDebuggerCommand>${OUTPUT_DIRECTORY}/${runner}.exe</LocalDebuggerCommand>
				<LocalDebuggerWorkingDirectory>${OUTPUT_DIRECTORY}</LocalDebuggerWorkingDirectory>
				<LocalDebuggerCommandArguments>-run_crytest -crytest_open_report</LocalDebuggerCommandArguments>
				<DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>
			</PropertyGroup>		
			<PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Release|x64'\">
				<LocalDebuggerCommand>${OUTPUT_DIRECTORY}/${runner}.exe</LocalDebuggerCommand>
				<LocalDebuggerWorkingDirectory>${OUTPUT_DIRECTORY}</LocalDebuggerWorkingDirectory>
				<LocalDebuggerCommandArguments>-run_crytest -crytest_open_report</LocalDebuggerCommandArguments>
				<DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>
			</PropertyGroup>
		</Project>")

endmacro()

# Run Unit Test
if (OPTION_ENGINE AND WINDOWS)
	generate_crytest_targets(run_crytest WindowsLauncher)
endif()

if (OPTION_SANDBOX AND WINDOWS)
	generate_crytest_targets(run_crytest_sandbox Sandbox)
endif()

if(WINDOWS AND EXISTS "${CRYENGINE_DIR}/Code/Tools/ShaderCacheGen/ShaderCacheGen")
	option(OPTION_SHADERCACHEGEN "Build the shader cache generator." OFF)
endif()

if (OPTION_SHADERCACHEGEN)
	add_subdirectory(Code/Tools/ShaderCacheGen/ShaderCacheGen)
endif()

if (OPTION_PAKTOOLS AND EXISTS "${CRYENGINE_DIR}/Code/Tools/PakEncrypt")
	add_subdirectory(Code/Tools/PakEncrypt)
endif()

if (OPTION_RC AND EXISTS "${CRYENGINE_DIR}/Code/Tools/RC")
	include(ExternalProject)
	ExternalProject_Add(RC
		CMAKE_ARGS 
            "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
            "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
            "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
            "-DCMAKE_BUILD_TYPE=$<$<CONFIG:Profile>:Release>$<$<NOT:$<CONFIG:Profile>>:$<CONFIG>>"
            "-DCMAKE_SYSTEM_VERSION=${CMAKE_SYSTEM_VERSION}"
		SOURCE_DIR "${CRYENGINE_DIR}/Code/Tools/RC"
		BUILD_COMMAND "${CMAKE_COMMAND}" --build "." --config $<$<CONFIG:Profile>:Release>$<$<NOT:$<CONFIG:Profile>>:$<CONFIG>>
		INSTALL_COMMAND echo "Skipping install"
	)
endif()

if (OPTION_PHYSDBGR)
	add_subdirectory(Code/Tools/PhysDebugger)
endif()

set(CMAKE_INSTALL_MESSAGE LAZY)
install(FILES "${TOOLS_CMAKE_DIR}/modules/CryCommonConfig.cmake" DESTINATION share/cmake)
install(FILES "${TOOLS_CMAKE_DIR}/modules/CryActionConfig.cmake" DESTINATION share/cmake)

copy_binary_files_to_target()
