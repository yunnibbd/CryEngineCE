cmake_minimum_required(VERSION 3.14)

set(CRYENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../.." CACHE PATH "CRYENGINE source directory")
get_filename_component(CRYENGINE_DIR "${CRYENGINE_DIR}" ABSOLUTE)
set(TOOLS_CMAKE_DIR "${CRYENGINE_DIR}/Tools/CMake")
set(PROJECT_BUILD 1)
set(PROJECT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
option(OPTION_ENGINE "Build the engine along with the project" OFF)

include("${TOOLS_CMAKE_DIR}/InitialSetup.cmake")
project(CryGameUISample LANGUAGES C CXX)
include("${TOOLS_CMAKE_DIR}/CommonOptions.cmake")
add_subdirectory("${CRYENGINE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/CRYENGINE")
include("${TOOLS_CMAKE_DIR}/Configure.cmake")

start_sources()
sources_platform(ALL)
add_sources("NoUberFile" SOURCE_GROUP "Sample" "SamplePlugin.cpp" "ProductionDemo.h" "resource.h")
end_sources()

CryEngineModule(CryGameUISample FORCE_SHARED SOLUTION_FOLDER "Project")
target_include_directories(${THIS_PROJECT} PRIVATE
	"${CRYENGINE_DIR}/Code/CryEngine/CryCommon"
	"${CRYENGINE_DIR}/Code/CryEngine/CryCommon/3rdParty"
	"${CRYENGINE_DIR}/Code/CryPlugins/CryGameUI/Interface")
