cmake_minimum_required(VERSION 3.24)
project(CryClothIPC LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Isolate the optional precision cloth solver and its dependencies from the
# engine DLLs. All consumers use CryCommon's portable C ABI.
set(IPC_TOOLKIT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(IPC_TOOLKIT_BUILD_PYTHON OFF CACHE BOOL "" FORCE)
set(IPC_TOOLKIT_WITH_CUDA OFF CACHE BOOL "" FORCE)
set(IPC_TOOLKIT_WITH_ABSEIL OFF CACHE BOOL "" FORCE)
set(IPC_TOOLKIT_WITH_SIMD OFF CACHE BOOL "Portable Windows CPU backend")
set(BUILD_SHARED_LIBS OFF)

set(CRY_CLOTH_IPC_SOURCE_DIR "" CACHE PATH "Local checkout of IPC Toolkit v1.6.2")
if(CRY_CLOTH_IPC_SOURCE_DIR)
    add_subdirectory("${CRY_CLOTH_IPC_SOURCE_DIR}" ipc-toolkit)
else()
    include(FetchContent)
    FetchContent_Declare(ipc_toolkit
        GIT_REPOSITORY https://github.com/ipc-sim/ipc-toolkit.git
        GIT_TAG 078cc9fd07852a2809880f064e8b61179080aaf5)
    FetchContent_MakeAvailable(ipc_toolkit)
endif()

set(CRY_CLOTH_PBD_SOURCE_DIR "" CACHE PATH "Local checkout of the pinned PositionBasedDynamics library")
if(CRY_CLOTH_PBD_SOURCE_DIR)
    set(CRY_CLOTH_PBD_ROOT "${CRY_CLOTH_PBD_SOURCE_DIR}")
else()
    include(FetchContent)
    FetchContent_Declare(studio_pbd
        GIT_REPOSITORY https://github.com/InteractiveComputerGraphics/PositionBasedDynamics.git
        GIT_TAG 10a70bc146a97873dc3c8fef372f5217e010542e
        GIT_SUBMODULES ""
        SOURCE_SUBDIR CryClothIPC_SourceOnly)
    FetchContent_MakeAvailable(studio_pbd)
    set(CRY_CLOTH_PBD_ROOT "${studio_pbd_SOURCE_DIR}")
endif()

# Compile the upstream CPU constraint implementation against the same Eigen
# dependency used by IPC. The full PBD demo, viewer and Python targets are
# outside the engine plug-in's dependency tree.
add_library(CryClothPBD STATIC
    "${CRY_CLOTH_PBD_ROOT}/PositionBasedDynamics/XPBD.cpp"
    "${CRY_CLOTH_PBD_ROOT}/PositionBasedDynamics/PositionBasedDynamics.cpp"
    "${CRY_CLOTH_PBD_ROOT}/PositionBasedDynamics/MathFunctions.cpp")
target_include_directories(CryClothPBD PUBLIC "${CRY_CLOTH_PBD_ROOT}")
target_compile_definitions(CryClothPBD PRIVATE USE_DOUBLE)
target_link_libraries(CryClothPBD PRIVATE Eigen3::Eigen)
set_source_files_properties(XpbdClothPredictor.cpp PROPERTIES COMPILE_DEFINITIONS USE_DOUBLE)

# Reuse NVIDIA's CPU source list without its legacy global MSVC flags or GPU
# dependencies. Keep the PhysX shared headers private to the isolated DLL.
function(cry_cloth_add_nvcloth)
    set(PROJECT_ROOT_DIR "${CRY_CLOTH_NVCLOTH_ROOT}/NvCloth")
    set(PXSHARED_ROOT_DIR "${CRY_CLOTH_NVCLOTH_ROOT}/PxShared")
    set(NVCLOTH_LIBTYPE STATIC)
    set(NVCLOTH_PLATFORM_SOURCE_FILES
        "${PROJECT_ROOT_DIR}/src/ps/windows/PsWindowsAtomic.cpp"
        "${PROJECT_ROOT_DIR}/src/avx/SwSolveConstraints.cpp")
    set(NVCLOTH_COMPILE_DEFS NV_CLOTH_ENABLE_CUDA=0 NV_CLOTH_ENABLE_DX11=0)
    include("${PROJECT_ROOT_DIR}/compiler/cmake/common/NvCloth.cmake")
    target_include_directories(NvCloth PUBLIC
        "${PROJECT_ROOT_DIR}/include" "${PROJECT_ROOT_DIR}/extensions/include"
        "${PXSHARED_ROOT_DIR}/include")
    target_compile_definitions(NvCloth PUBLIC NV_CLOTH_IMPORT=)
    target_compile_definitions(NvCloth PRIVATE _CRT_SECURE_NO_WARNINGS WIN32)
    if(MSVC)
        # NvCloth 1.1.6 includes the legacy MSVC spelling of this header.
        # Supply the standard header without modifying the upstream source.
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/nvcloth-compat")
        file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/nvcloth-compat/typeinfo.h" CONTENT "#include <typeinfo>\n")
        target_include_directories(NvCloth PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/nvcloth-compat")
        set_source_files_properties("${PROJECT_ROOT_DIR}/src/avx/SwSolveConstraints.cpp"
            PROPERTIES COMPILE_OPTIONS /arch:AVX)
    endif()
endfunction()

add_library(CryClothIPC SHARED IpcClothBackend.cpp PhysicalClothAsset.cpp XpbdClothPredictor.cpp)
target_link_libraries(CryClothIPC PRIVATE CryClothPBD ipc::toolkit igl::core igl::predicates tight_inclusion::tight_inclusion)

option(CRY_CLOTH_ENABLE_NVCLOTH "Build the comparative NvCloth backend for cloth QA" OFF)
if(CRY_CLOTH_ENABLE_NVCLOTH)
    set(CRY_CLOTH_NVCLOTH_SOURCE_DIR "" CACHE PATH "Local checkout of NVIDIA NvCloth 1.1.6")
    if(CRY_CLOTH_NVCLOTH_SOURCE_DIR)
        set(CRY_CLOTH_NVCLOTH_ROOT "${CRY_CLOTH_NVCLOTH_SOURCE_DIR}")
    else()
        include(FetchContent)
        FetchContent_Declare(studio_nvcloth
            GIT_REPOSITORY https://github.com/NVIDIAGameWorks/NvCloth.git
            GIT_TAG 6e86b1838ae185c527744d475d34777ff69c1b8a
            GIT_SUBMODULES ""
            SOURCE_SUBDIR CryClothIPC_SourceOnly)
        FetchContent_MakeAvailable(studio_nvcloth)
        set(CRY_CLOTH_NVCLOTH_ROOT "${studio_nvcloth_SOURCE_DIR}")
    endif()
    cry_cloth_add_nvcloth()
    target_sources(CryClothIPC PRIVATE NvClothRealtime.cpp)
    target_compile_definitions(CryClothIPC PRIVATE CRY_CLOTH_WITH_NVCLOTH)
    target_link_libraries(CryClothIPC PRIVATE NvCloth)
    configure_file("${CRY_CLOTH_NVCLOTH_ROOT}/NvCloth/license.txt" "${CMAKE_CURRENT_BINARY_DIR}/NvCloth-LICENSE.txt" COPYONLY)
    configure_file("${CRY_CLOTH_NVCLOTH_ROOT}/PxShared/license.txt" "${CMAKE_CURRENT_BINARY_DIR}/NvCloth-PxShared-LICENSE.txt" COPYONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/NvCloth-LICENSE.txt"
                  "${CMAKE_CURRENT_BINARY_DIR}/NvCloth-PxShared-LICENSE.txt"
            DESTINATION ThirdPartyLicenses COMPONENT CryClothRuntime)
endif()
target_compile_definitions(CryClothIPC PRIVATE CRY_CLOTH_IPC_EXPORTS)
target_include_directories(CryClothIPC PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../../CryCommon")

if(MSVC)
    target_compile_options(CryClothIPC PRIVATE /bigobj /EHsc)
    target_compile_options(CryClothPBD PRIVATE /bigobj /EHsc)
endif()

configure_file("${CRY_CLOTH_PBD_ROOT}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/PositionBasedDynamics-LICENSE.txt" COPYONLY)
if(CRY_CLOTH_IPC_SOURCE_DIR)
    configure_file("${CRY_CLOTH_IPC_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/IPC-Toolkit-LICENSE.txt" COPYONLY)
else()
    configure_file("${ipc_toolkit_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/IPC-Toolkit-LICENSE.txt" COPYONLY)
endif()

install(TARGETS CryClothIPC
        RUNTIME DESTINATION . COMPONENT CryClothRuntime
        LIBRARY DESTINATION . COMPONENT CryClothRuntime)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/IPC-Toolkit-LICENSE.txt"
              "${CMAKE_CURRENT_BINARY_DIR}/PositionBasedDynamics-LICENSE.txt"
        DESTINATION ThirdPartyLicenses COMPONENT CryClothRuntime)
