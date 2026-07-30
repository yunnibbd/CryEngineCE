# Use the Python interpreter bundled with the engine SDK for source validation.
# This keeps project generation independent of machine-wide Python installations.

include_guard(GLOBAL)

get_filename_component(_CRY_VALIDATION_ENGINE_DIR "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

function(_cry_resolve_validation_python out_executable out_home out_bin)
	get_property(search_complete GLOBAL PROPERTY CRY_VALIDATION_PYTHON_SEARCH_COMPLETE SET)
	if(NOT search_complete)
		set(python_executable "")
		set(python_home "")
		set(python_bin "")

		if(WINDOWS OR WIN32)
			set(bundled_python_home "${_CRY_VALIDATION_ENGINE_DIR}/Code/SDKs/Python")
			set(bundled_python_executable "${bundled_python_home}/x64/Unused/python.exe")
			set(bundled_python_bin "${bundled_python_home}/x64/bin")

			if(EXISTS "${bundled_python_executable}" AND EXISTS "${bundled_python_bin}/python37.dll")
				execute_process(
					COMMAND "${CMAKE_COMMAND}" -E env
						"PYTHONHOME=${bundled_python_home}"
						"PATH=${bundled_python_bin}"
						"${bundled_python_executable}" -c "import sys; assert sys.version_info.major == 3"
					RESULT_VARIABLE bundled_python_result
					OUTPUT_QUIET
					ERROR_QUIET
				)
				if(bundled_python_result EQUAL 0)
					set(python_executable "${bundled_python_executable}")
					set(python_home "${bundled_python_home}")
					set(python_bin "${bundled_python_bin}")
				endif()
			endif()
		endif()

		set_property(GLOBAL PROPERTY CRY_VALIDATION_PYTHON_SEARCH_COMPLETE TRUE)
		set_property(GLOBAL PROPERTY CRY_VALIDATION_PYTHON_EXECUTABLE "${python_executable}")
		set_property(GLOBAL PROPERTY CRY_VALIDATION_PYTHON_HOME "${python_home}")
		set_property(GLOBAL PROPERTY CRY_VALIDATION_PYTHON_BIN "${python_bin}")
	endif()

	get_property(python_executable GLOBAL PROPERTY CRY_VALIDATION_PYTHON_EXECUTABLE)
	get_property(python_home GLOBAL PROPERTY CRY_VALIDATION_PYTHON_HOME)
	get_property(python_bin GLOBAL PROPERTY CRY_VALIDATION_PYTHON_BIN)

	if(NOT python_executable)
		get_property(warning_emitted GLOBAL PROPERTY CRY_VALIDATION_PYTHON_WARNING_EMITTED SET)
		if(NOT warning_emitted)
			message(WARNING
				"The engine SDK Python 3 runtime was not found or could not be started. "
				"MFC/ATL/editor source validation checks will be skipped. "
				"Extract the engine SDK archive to Code/SDKs to enable them."
			)
			set_property(GLOBAL PROPERTY CRY_VALIDATION_PYTHON_WARNING_EMITTED TRUE)
		endif()
	endif()

	set(${out_executable} "${python_executable}" PARENT_SCOPE)
	set(${out_home} "${python_home}" PARENT_SCOPE)
	set(${out_bin} "${python_bin}" PARENT_SCOPE)
endfunction()

function(cry_add_python_validation target script)
	_cry_resolve_validation_python(python_executable python_home python_bin)
	if(NOT python_executable)
		return()
	endif()

	add_custom_command(TARGET ${target} PRE_BUILD
		COMMAND "${CMAKE_COMMAND}" -E env
			PYTHONUTF8=1
			"PYTHONHOME=${python_home}"
			"PATH=${python_bin}"
			"${python_executable}" "${script}" ${ARGN}
		WORKING_DIRECTORY "${_CRY_VALIDATION_ENGINE_DIR}"
		VERBATIM
	)
endfunction()

function(cry_create_python_validation_target target script)
	_cry_resolve_validation_python(python_executable python_home python_bin)
	if(NOT python_executable OR TARGET ${target})
		return()
	endif()

	add_custom_target(${target}
		COMMAND "${CMAKE_COMMAND}" -E env
			PYTHONUTF8=1
			"PYTHONHOME=${python_home}"
			"PATH=${python_bin}"
			"${python_executable}" "${script}" ${ARGN}
		WORKING_DIRECTORY "${_CRY_VALIDATION_ENGINE_DIR}"
		VERBATIM
	)
endfunction()
