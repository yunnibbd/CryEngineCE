include_guard(GLOBAL)

function(cry_add_shader_cache target platform output shader_cache_gen dxc compiler)
	set(selector "${CRYENGINE_DIR}/Tools/CryVersionSelector")
	set(resources "${CRYENGINE_DIR}/Code/GameSDK/Resources")
	set(shader_lists "${resources}/WebShaderList.txt")
	set(compiler_option --tint)
	if(platform STREQUAL "metal")
		list(APPEND shader_lists "${resources}/MetalShaderList.txt")
		set(compiler_option --converter)
	endif()
	foreach(shader_list IN LISTS shader_lists)
		list(APPEND shader_list_args --shader-list "${shader_list}")
	endforeach()

	file(GLOB_RECURSE cryfx_sources LIST_DIRECTORIES FALSE CONFIGURE_DEPENDS
		"${CRYENGINE_DIR}/Engine/Shaders/HWScripts/*")
	file(GLOB shader_extensions LIST_DIRECTORIES FALSE CONFIGURE_DEPENDS
		"${CRYENGINE_DIR}/Engine/Shaders/*.ext")
	set(tool_dependencies ${ARGN})
	foreach(tool IN ITEMS "${shader_cache_gen}" "${dxc}" "${compiler}")
		if(EXISTS "${tool}" OR tool MATCHES "^\\$<TARGET_FILE:")
			list(APPEND tool_dependencies "${tool}")
		endif()
	endforeach()
	get_filename_component(dxc_dir "${dxc}" DIRECTORY)
	if(EXISTS "${dxc_dir}/dxcompiler.dll")
		list(APPEND tool_dependencies "${dxc_dir}/dxcompiler.dll")
	endif()

	add_custom_command(OUTPUT "${output}"
		COMMAND "${Python3_EXECUTABLE}" "${selector}/shader_cache_gen.py" "${platform}"
			--shader-cache-gen "${shader_cache_gen}" ${shader_list_args} --dxc "${dxc}"
			${compiler_option} "${compiler}" --output "${output}"
		DEPENDS ${cryfx_sources} ${shader_extensions} ${shader_lists} ${tool_dependencies}
			"${CRYENGINE_DIR}/cryengine.cryengine" "${selector}/shader_cache_gen.py"
			"${selector}/shader_cache_host.py" "${selector}/web_shader_compile.py" "${selector}/metal_shader_compile.py"
		COMMENT "Cooking ${platform} shader cache from CryFX"
		USES_TERMINAL VERBATIM
	)
	add_custom_target(${target} DEPENDS "${output}")
endfunction()
