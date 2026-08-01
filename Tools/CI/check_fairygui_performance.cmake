cmake_minimum_required(VERSION 3.19)

foreach(_required FAIRYGUI_PERFORMANCE_BASELINE FAIRYGUI_PERFORMANCE_CANDIDATE)
	if(NOT DEFINED ${_required} OR "${${_required}}" STREQUAL "")
		message(FATAL_ERROR "${_required} is required")
	endif()
	if(NOT EXISTS "${${_required}}")
		message(FATAL_ERROR "${_required} does not exist: ${${_required}}")
	endif()
endforeach()

file(READ "${FAIRYGUI_PERFORMANCE_BASELINE}" _baseline_json)
file(READ "${FAIRYGUI_PERFORMANCE_CANDIDATE}" _candidate_json)

function(_fairygui_json_number out_value json path0 path1)
	string(JSON _value ERROR_VARIABLE _error GET "${json}" "${path0}" "${path1}")
	if(_error)
		message(FATAL_ERROR "Missing or invalid JSON number ${path0}.${path1}: ${_error}")
	endif()
	set(${out_value} "${_value}" PARENT_SCOPE)
endfunction()

_fairygui_json_number(_time_ratio "${_baseline_json}" limits timeRegressionRatio)
_fairygui_json_number(_memory_ratio "${_baseline_json}" limits memoryRegressionRatio)
_fairygui_json_number(_maximum_retained "${_baseline_json}" limits maximumRetainedBytes)
_fairygui_json_number(_required_commands "${_baseline_json}" limits requiredDrawCommands)

set(_time_metrics
	parserMedianMilliseconds
	componentConstructionMedianMilliseconds
	layoutAndCommandGenerationP95Milliseconds)
set(_memory_metrics
	parserPeakAllocatedBytes
	componentConstructionPeakAllocatedBytes)

foreach(_metric IN LISTS _time_metrics)
	_fairygui_json_number(_baseline "${_baseline_json}" metrics "${_metric}")
	_fairygui_json_number(_maximum "${_baseline_json}" maximums "${_metric}")
	_fairygui_json_number(_candidate "${_candidate_json}" metrics "${_metric}")
	if(_candidate GREATER _maximum)
		message(FATAL_ERROR
			"FairyGUI performance regression: ${_metric}=${_candidate}, baseline=${_baseline}, maximum=${_maximum} (${_time_ratio}x)")
	endif()
	message(STATUS "FairyGUI ${_metric}: ${_candidate} (baseline ${_baseline}, maximum ${_maximum})")
endforeach()

foreach(_metric IN LISTS _memory_metrics)
	_fairygui_json_number(_baseline "${_baseline_json}" metrics "${_metric}")
	_fairygui_json_number(_maximum "${_baseline_json}" maximums "${_metric}")
	_fairygui_json_number(_candidate "${_candidate_json}" metrics "${_metric}")
	if(_candidate GREATER _maximum)
		message(FATAL_ERROR
			"FairyGUI peak-memory regression: ${_metric}=${_candidate}, baseline=${_baseline}, maximum=${_maximum} (${_memory_ratio}x)")
	endif()
	message(STATUS "FairyGUI ${_metric}: ${_candidate} bytes (baseline ${_baseline}, maximum ${_maximum})")
endforeach()

_fairygui_json_number(_retained "${_candidate_json}" metrics componentLifecycleRetainedBytes)
if(_retained GREATER _maximum_retained)
	message(FATAL_ERROR
		"FairyGUI lifecycle retained ${_retained} bytes; limit is ${_maximum_retained} bytes")
endif()

_fairygui_json_number(_commands "${_candidate_json}" metrics compatibleNodeDrawCommands)
if(NOT _commands EQUAL _required_commands)
	message(FATAL_ERROR
		"FairyGUI compatible-node draw commands=${_commands}; required=${_required_commands}")
endif()

message(STATUS "FairyGUI reference-machine performance baseline passed")
