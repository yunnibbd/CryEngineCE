# Build the pinned SDK out of tree. Run explicitly, never during engine configuration.
cmake_minimum_required(VERSION 3.30)
if(NOT CMAKE_HOST_WIN32)
    message(FATAL_ERROR "The NRD package for CryRenderPathTracing targets Win64")
endif()
get_filename_component(repo "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
if(NOT NRD_WORK)
    set(NRD_WORK "${repo}/solutions_cmake/pathtracing-nrd")
endif()
if(NOT NRD_ROOT)
    set(NRD_ROOT "${repo}/Code/SDKs/NRD")
endif()
if(NOT DXC)
    find_program(DXC dxc HINTS "$ENV{VULKAN_SDK}/Bin" REQUIRED)
endif()
find_package(Git REQUIRED)
set(source "${NRD_WORK}/NRD")
set(build "${NRD_WORK}/build")
set(version 8f12a22fc90e6a3c7f5da4c9c3103633c842963a)
if(NOT EXISTS "${source}/.git")
    file(MAKE_DIRECTORY "${NRD_WORK}")
    execute_process(COMMAND "${GIT_EXECUTABLE}" clone --branch v4.18.0 --depth 1
        https://github.com/NVIDIA-RTX/NRD.git "${source}" COMMAND_ERROR_IS_FATAL ANY)
endif()
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${source}" rev-parse HEAD
    OUTPUT_VARIABLE commit OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
if(NOT commit STREQUAL version)
    message(FATAL_ERROR "Expected NRD v4.18.0 in ${source}. Use an empty NRD_WORK folder.")
endif()
set(generator)
if(VS_GENERATOR)
    list(APPEND generator -G "${VS_GENERATOR}")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${source}" -B "${build}" ${generator} -A x64
    -DNRD_STATIC_LIBRARY=ON -DNRD_EMBEDS_SPIRV_SHADERS=ON -DNRD_EMBEDS_DXIL_SHADERS=OFF -DNRD_EMBEDS_DXBC_SHADERS=OFF
    -DNRD_SUPPORTS_QUAD_INTRINSICS=OFF -DNRD_NORMAL_ENCODING=2 -DNRD_ROUGHNESS_ENCODING=1
    "-DSHADERMAKE_DXC_VK_PATH=${DXC}" "-DSHADERMAKE_DXC_PATH=${DXC}" -DSHADERMAKE_FIND_DXC=OFF -DSHADERMAKE_FIND_FXC=OFF
    COMMAND_ERROR_IS_FATAL ANY)
foreach(config Release Debug)
    execute_process(COMMAND "${CMAKE_COMMAND}" --build "${build}" --config ${config} --target NRD --parallel 4
        COMMAND_ERROR_IS_FATAL ANY)
    file(COPY "${source}/_Bin/${config}/NRD.lib" "${build}/_deps/shadermake-build/${config}/ShaderMakeBlob.lib"
        DESTINATION "${NRD_ROOT}/Lib/${config}")
endforeach()
file(COPY "${source}/Include" "${source}/LICENSE.txt" DESTINATION "${NRD_ROOT}")
file(COPY "${source}/Shaders/NRD.hlsli" "${source}/Shaders/NRDConfig.hlsli" DESTINATION "${NRD_ROOT}/Shaders")
message(STATUS "Installed NRD ${commit} in ${NRD_ROOT}")
