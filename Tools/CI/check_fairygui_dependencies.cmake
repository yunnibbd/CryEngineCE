cmake_minimum_required(VERSION 3.14)

if(NOT DEFINED REPOSITORY_ROOT OR NOT IS_DIRECTORY "${REPOSITORY_ROOT}")
	message(FATAL_ERROR "REPOSITORY_ROOT must name the CryEngine repository")
endif()

set(required_files
	"Code/SDKs/harfbuzz/src/harfbuzz.cc"
	"Code/SDKs/harfbuzz/src/hb-ft.cc"
	"Code/SDKs/harfbuzz/COPYING"
	"Code/SDKs/harfbuzz/AUTHORS"
	"Code/SDKs/harfbuzz/UPSTREAM.md"
	"Code/SDKs/sheenbidi/Source/SheenBidi.c"
	"Code/SDKs/sheenbidi/Headers/SheenBidi/SBAlgorithm.h"
	"Code/SDKs/sheenbidi/Headers/SheenBidi/SBParagraph.h"
	"Code/SDKs/sheenbidi/LICENSE"
	"Code/SDKs/sheenbidi/README.md"
	"Code/SDKs/sheenbidi/UPSTREAM.md"
	"Code/Libs/harfbuzz/CMakeLists.txt"
	"Code/Libs/sheenbidi/CMakeLists.txt")

foreach(relative_path IN LISTS required_files)
	if(NOT EXISTS "${REPOSITORY_ROOT}/${relative_path}")
		message(FATAL_ERROR "Required FairyGUI dependency file is missing: ${relative_path}")
	endif()
endforeach()

file(READ "${REPOSITORY_ROOT}/Code/SDKs/harfbuzz/UPSTREAM.md" harfbuzz_upstream)
foreach(required_text IN ITEMS
	"Release: `14.2.1`"
	"Commit: `56feae4035bdd48f62ba2b8d8c16232d4d89b3a4`"
	"a54a5d8e9380a41fbb762ce367bcbf7704792dfca0d93f1bbca86c5a57902e0e")
	string(FIND "${harfbuzz_upstream}" "${required_text}" position)
	if(position EQUAL -1)
		message(FATAL_ERROR "HarfBuzz provenance is incomplete: ${required_text}")
	endif()
endforeach()

file(READ "${REPOSITORY_ROOT}/Code/SDKs/sheenbidi/UPSTREAM.md" sheenbidi_upstream)
foreach(required_text IN ITEMS
	"Version: `v3.0.0`"
	"Commit: `cfe430e7375a7845b679adae9d51dac6deaa8858`"
	"86c56014034739ba39a24c23eb00323b0bf6f737354f665786015fca842af786")
	string(FIND "${sheenbidi_upstream}" "${required_text}" position)
	if(position EQUAL -1)
		message(FATAL_ERROR "SheenBidi provenance is incomplete: ${required_text}")
	endif()
endforeach()

file(READ "${REPOSITORY_ROOT}/Code/Libs/harfbuzz/CMakeLists.txt" harfbuzz_cmake)
file(READ "${REPOSITORY_ROOT}/Code/Libs/sheenbidi/CMakeLists.txt" sheenbidi_cmake)
if(NOT harfbuzz_cmake MATCHES "SDK_DIR}/harfbuzz/src/harfbuzz\\.cc"
	OR NOT harfbuzz_cmake MATCHES "target_link_libraries\\([^\\n]*freetype")
	message(FATAL_ERROR "HarfBuzz must build from the vendored amalgamation and pinned FreeType")
endif()
if(NOT sheenbidi_cmake MATCHES "SDK_DIR}/sheenbidi/Source/SheenBidi\\.c"
	OR NOT sheenbidi_cmake MATCHES "SB_CONFIG_UNITY")
	message(FATAL_ERROR "SheenBidi must build from the vendored unity source")
endif()

set(all_dependency_text "${harfbuzz_cmake}\n${sheenbidi_cmake}")
if(all_dependency_text MATCHES "FetchContent|ExternalProject|file\\(DOWNLOAD|git clone|curl|wget")
	message(FATAL_ERROR "FairyGUI text dependencies must not download sources during configure or build")
endif()

message(STATUS "FairyGUI HarfBuzz and SheenBidi source delivery/provenance verified")
