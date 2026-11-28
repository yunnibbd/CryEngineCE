# Replace the checked-in source only after the host tool has finished successfully.
string(RANDOM temp_suffix)
set(temp_file "${OUTPUT}.${temp_suffix}.tmp")
execute_process(COMMAND "${GENERATOR}" OUTPUT_FILE "${temp_file}" RESULT_VARIABLE result)
if(NOT "${result}" STREQUAL "0")
	file(REMOVE "${temp_file}")
	message(FATAL_ERROR "${GENERATOR} failed to generate ${OUTPUT}: ${result}")
endif()
file(RENAME "${temp_file}" "${OUTPUT}")
