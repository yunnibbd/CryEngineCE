include_guard(GLOBAL)
# Header guard to avoid duplicate execution when configuring (template) projects with OPTION_ENGINE
# Templates include Configure.cmake and add_subdirectory(${CRYENGINE_DIR}) which also includes Configure.cmake
# Templates do need Configure.cmake to set up some defines.
# In order to not have duplicate add_subdirectory calls (which causes errors), we need an include guard here.

if(WINDOWS AND OPTION_ENGINE AND CMAKE_GENERATOR MATCHES "^Visual Studio")
	option(OPTION_WEB_BUILD_TARGETS "Include WebAssembly renderer and launcher build targets in the Windows solution" OFF)
	if(OPTION_WEB_BUILD_TARGETS)
		include("${TOOLS_CMAKE_DIR}/WebBuildTargets.cmake")
	endif()
endif()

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
	
if(OPTION_ENGINE AND NOT PROJECT_BUILD)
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
	set(build_shader_cache_gen OFF)
	if(OPTION_ENGINE AND NOT OPTION_STATIC_LINKING)
		set(build_shader_cache_gen ON)
	endif()
	option(OPTION_SHADERCACHEGEN "Build the shader cache generator." ${build_shader_cache_gen})
endif()

if (OPTION_SHADERCACHEGEN)
	add_subdirectory(Code/Tools/ShaderCacheGen/ShaderCacheGen)
endif()

if(WINDOWS AND TARGET ShaderCacheGen AND TARGET CryRenderD3D11 AND TARGET CrySystem AND NOT OPTION_STATIC_LINKING)
	option(OPTION_METAL_SHADER_CACHE "Build the Metal shader cache on this Windows build host" OFF)
	if(OPTION_METAL_SHADER_CACHE)
		find_package(Python3 REQUIRED COMPONENTS Interpreter)
		find_program(CRY_METAL_DXC NAMES dxc)
		add_subdirectory(Code/Tools/MetalShaderCompiler EXCLUDE_FROM_ALL)
		include("${TOOLS_CMAKE_DIR}/ShaderCache.cmake")
		set(metal_shader_cache "${CMAKE_BINARY_DIR}/Engine/Shaders/Metal/ShaderCache.pak")
		cry_add_shader_cache(MetalShaderCache metal "${metal_shader_cache}" "$<TARGET_FILE:ShaderCacheGen>"
			"${CRY_METAL_DXC}" "$<TARGET_FILE:CryMetalShaderCompiler>"
			"$<TARGET_FILE:CryRenderD3D11>" "$<TARGET_FILE:CrySystem>")
		set_target_properties(MetalShaderCache PROPERTIES EXCLUDE_FROM_DEFAULT_BUILD TRUE)
		set_solution_folder("ShaderCacheGen" MetalShaderCache)
		set_solution_folder("ShaderCacheGen" CryMetalShaderCompiler)
		install(FILES "${metal_shader_cache}" DESTINATION "Engine/Shaders/Metal"
			COMPONENT MetalShaderCache EXCLUDE_FROM_ALL)
	endif()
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
		# The nested build tracks edits to the local RC sources and build settings.
		BUILD_ALWAYS TRUE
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
