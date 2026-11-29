start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Source Files"
		"Main.cpp"
)
end_sources()

CryLauncher(WebLauncher SOLUTION_FOLDER "Launcher")
set_target_properties(WebLauncher PROPERTIES SUFFIX ".html")
set(webgpu_device_dir "${CRYENGINE_DIR}/Code/CryEngine/RenderDll/XRenderD3D9/DeviceManager/WebGPU")
target_sources(WebLauncher PRIVATE
	"${webgpu_device_dir}/WebGPUDevice.cpp" "${webgpu_device_dir}/WebGPUDevice.h"
	"${webgpu_device_dir}/WebGPUShaderLibrary.cpp" "${webgpu_device_dir}/WebGPUShaderLibrary.h"
)
target_include_directories(WebLauncher PRIVATE "${webgpu_device_dir}")
if(PLUGIN_CRYGAMEUI)
	set(ui2d_dir "${CRYENGINE_DIR}/Code/CryEngine/RenderDll/Common/UI2D")
	target_sources(WebLauncher PRIVATE
		"${webgpu_device_dir}/WebGPUUI2D.cpp" "${webgpu_device_dir}/WebGPUUI2D.h"
		"${ui2d_dir}/UI2DFramePool.cpp" "${ui2d_dir}/UI2DFramePool.h"
	)
	set_source_files_properties("${ui2d_dir}/UI2DFramePool.cpp" PROPERTIES COMPILE_DEFINITIONS NOT_USE_CRY_MEMORY_MANAGER)
	target_include_directories(WebLauncher PRIVATE "${ui2d_dir}" "${CRYENGINE_DIR}/Code/CryPlugins/CryGameUI/Interface")
	target_compile_definitions(WebLauncher PRIVATE CRY_WEB_UI2D)
endif()
target_link_libraries(WebLauncher PRIVATE SDL2 freetype)
if(AUDIO_SDL_MIXER)
	target_link_libraries(WebLauncher PRIVATE sdl_mixer)
endif()
target_compile_options(WebLauncher PRIVATE "--use-port=emdawnwebgpu")
target_link_options(WebLauncher PRIVATE
	"--use-port=emdawnwebgpu"
	"SHELL:--pre-js \"${CMAKE_CURRENT_SOURCE_DIR}/Preload.js\""
	"SHELL:--pre-js \"${CMAKE_CURRENT_SOURCE_DIR}/BrowserInput.js\""
	"SHELL:--shell-file \"${CMAKE_CURRENT_SOURCE_DIR}/Shell.html\""
	"-sEXPORTED_RUNTIME_METHODS=ccall"
	"-sFORCE_FILESYSTEM=1"
	"-lidbfs.js"
	"-sALLOW_MEMORY_GROWTH=1"
	"-sSTACK_SIZE=2097152"
)
set_property(TARGET WebLauncher APPEND PROPERTY LINK_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/Preload.js" "${CMAKE_CURRENT_SOURCE_DIR}/BrowserInput.js"
	"${CMAKE_CURRENT_SOURCE_DIR}/Shell.html")
add_custom_command(TARGET WebLauncher POST_BUILD
	COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/AssetWorker.js"
		"$<TARGET_FILE_DIR:WebLauncher>/AssetWorker.js"
	VERBATIM
)
set_property(TARGET WebLauncher APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/AssetWorker.js")

set(CRY_WEB_COOKED_RESOURCES "" CACHE PATH "Directory containing the cooked project resources")
set(CRY_WEB_PACKAGE_LAYOUT "" CACHE FILEPATH "Resource group layout for the Web package")
set(CRY_WEB_STARTUP_BUDGET "67108864" CACHE STRING "Startup resource budget in bytes")
set(CRY_WEB_RESIDENT_BUDGET "536870912" CACHE STRING "Maximum resident resource bytes")
set(CRY_WEB_SHADER_MANIFEST "" CACHE FILEPATH "Shader variants to build from generated HLSL")
if(CRY_WEB_SHADER_MANIFEST OR (CRY_WEB_COOKED_RESOURCES AND CRY_WEB_PACKAGE_LAYOUT))
	find_package(Python3 REQUIRED COMPONENTS Interpreter)
endif()
if(CRY_WEB_SHADER_MANIFEST)
	find_program(CRY_WEB_DXC NAMES dxc REQUIRED)
	find_program(CRY_WEB_TINT NAMES tint REQUIRED)
	set(shader_output "${CMAKE_BINARY_DIR}/WebShaders")
	add_custom_target(WebShaders
		COMMAND "${Python3_EXECUTABLE}" "${CRYENGINE_DIR}/Tools/CryVersionSelector/web_shader_compile.py"
			--manifest "${CRY_WEB_SHADER_MANIFEST}" --output "${shader_output}"
			--dxc "${CRY_WEB_DXC}" --tint "${CRY_WEB_TINT}"
		VERBATIM
	)
	set(web_package_shaders --shaders "${shader_output}")
	set_solution_folder("Launcher" WebShaders)
endif()
if(CRY_WEB_COOKED_RESOURCES AND CRY_WEB_PACKAGE_LAYOUT)
	add_custom_target(WebPackage
		COMMAND "${Python3_EXECUTABLE}" "${CRYENGINE_DIR}/Tools/CryVersionSelector/web_package.py"
			--launcher "$<TARGET_FILE:WebLauncher>"
			--resources "${CRY_WEB_COOKED_RESOURCES}"
			--layout "${CRY_WEB_PACKAGE_LAYOUT}"
			--startup-budget "${CRY_WEB_STARTUP_BUDGET}"
			--resident-budget "${CRY_WEB_RESIDENT_BUDGET}"
			--output "${CMAKE_BINARY_DIR}/WebPackage"
			${web_package_shaders}
		DEPENDS WebLauncher
		VERBATIM
	)
	if(TARGET WebShaders)
		add_dependencies(WebPackage WebShaders)
	endif()
	set_solution_folder("Launcher" WebPackage)
endif()
