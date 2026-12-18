# A standalone build lets a headless render host exercise the same library.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.16)
    project(CryPathTracing LANGUAGES CXX)
endif()

# The CPU implementation can also be compiled on its own by offline tools.
add_library(CryRenderPathTracing STATIC PathTracer.cpp ../../CryCommon/CryRenderer/IPathTracer.h)
target_include_directories(CryRenderPathTracing PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../../CryCommon")
target_compile_features(CryRenderPathTracing PUBLIC cxx_std_17)
set_target_properties(CryRenderPathTracing PROPERTIES FOLDER "CryEngine/Rendering")
if(MSVC)
    target_compile_options(CryRenderPathTracing PRIVATE /EHsc /permissive-)
else()
    target_compile_options(CryRenderPathTracing PRIVATE -fexceptions)
    set_target_properties(CryRenderPathTracing PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

option(OPTION_RENDER_PATH_TRACING_DXR "Build the Windows DXR 1.1 inline ray tracing backend" ON)
if(WIN32 AND OPTION_RENDER_PATH_TRACING_DXR)
    # Use the SDK compiler at build time. No external shader file or DXC DLL is
    # needed in a packaged game, and non-DXR devices retain the CPU backend.
    get_filename_component(kits "[HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots;KitsRoot10]" ABSOLUTE)
    find_program(CRY_PATH_TRACING_DXC dxc
        HINTS "${kits}/bin/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}/x64"
              "$ENV{WindowsSdkVerBinPath}/x64" "$ENV{WindowsSdkDir}/bin/$ENV{WindowsSDKVersion}/x64")
    if(CRY_PATH_TRACING_DXC)
        set(dxil "${CMAKE_CURRENT_BINARY_DIR}/PathTracingCS.h")
        add_custom_command(OUTPUT "${dxil}"
            COMMAND "${CRY_PATH_TRACING_DXC}" -T cs_6_5 -E Trace -O3 -WX -Ges
                -Fh "${dxil}" -Vn g_PathTracingCS "${CMAKE_CURRENT_SOURCE_DIR}/PathTracing.hlsl"
            DEPENDS PathTracing.hlsl VERBATIM)
        target_sources(CryRenderPathTracing PRIVATE DxrBackend.cpp DxrBackend.h "${dxil}")
        target_include_directories(CryRenderPathTracing PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
        target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_DXR=1)
        target_link_libraries(CryRenderPathTracing PRIVATE dxgi)
    else()
        message(WARNING "No Windows SDK dxc found. DXR tracing disabled.")
    endif()
endif()


option(OPTION_RENDER_PATH_TRACING_VULKAN "Enable Vulkan 1.2 KHR ray queries when build tools are available" ON)
if(OPTION_RENDER_PATH_TRACING_VULKAN)
    # The legacy raster renderer has its own SDK. Do not change its include
    # directories or force other renderers to depend on the Vulkan loader.
    find_path(CRY_PATH_TRACING_VULKAN_INCLUDE_DIR vulkan/vulkan_core.h
        HINTS "$ENV{VULKAN_SDK}/Include" "$ENV{VULKAN_SDK}/include")
    find_program(CRY_PATH_TRACING_SPIRV_DXC dxc HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")
    if(CRY_PATH_TRACING_VULKAN_INCLUDE_DIR AND CRY_PATH_TRACING_SPIRV_DXC)
        file(STRINGS "${CRY_PATH_TRACING_VULKAN_INCLUDE_DIR}/vulkan/vulkan_core.h"
            has_ray_query REGEX "^#define VK_KHR_ray_query " LIMIT_COUNT 1)
        execute_process(COMMAND "${CRY_PATH_TRACING_SPIRV_DXC}" -help
            OUTPUT_VARIABLE dxc_help ERROR_QUIET TIMEOUT 10)
    endif()
    if(has_ray_query AND dxc_help MATCHES "-spirv +")
        set(spv "${CMAKE_CURRENT_BINARY_DIR}/PathTracingSpv.h")
        add_custom_command(OUTPUT "${spv}"
            COMMAND "${CRY_PATH_TRACING_SPIRV_DXC}" -T cs_6_5 -E Trace -O3 -WX -Ges
                -spirv -fspv-target-env=vulkan1.2 -fvk-use-scalar-layout -fvk-u-shift 6 0
                -Fh "${spv}" -Vn g_PathTracingSpv "${CMAKE_CURRENT_SOURCE_DIR}/PathTracing.hlsl"
            DEPENDS PathTracing.hlsl "${CRY_PATH_TRACING_SPIRV_DXC}" VERBATIM)
        foreach(entry Skin LiveTrace LiveSpatial Resolve Detail)
            set(live "${CMAKE_CURRENT_BINARY_DIR}/PathTracing${entry}.h")
            add_custom_command(OUTPUT "${live}"
                COMMAND "${CRY_PATH_TRACING_SPIRV_DXC}" -T cs_6_5 -E ${entry} -O3 -WX -Ges
                    -spirv -fspv-target-env=vulkan1.2 -fvk-use-scalar-layout
                    -Fh "${live}" -Vn g_PathTracing${entry} "${CMAKE_CURRENT_SOURCE_DIR}/Realtime.hlsl"
                DEPENDS Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli PathTracing.hlsl "${CRY_PATH_TRACING_SPIRV_DXC}" VERBATIM)
            target_sources(CryRenderPathTracing PRIVATE "${live}")
        endforeach()
        target_sources(CryRenderPathTracing PRIVATE VulkanBackend.cpp VulkanBackend.h GpuScene.h "${spv}"
            VulkanRealtime.inl ../../CryCommon/CryRenderer/IRealtimePathTracer.h)
        target_include_directories(CryRenderPathTracing BEFORE PRIVATE
            "${CRY_PATH_TRACING_VULKAN_INCLUDE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
        target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_VULKAN=1)
        target_link_libraries(CryRenderPathTracing PRIVATE ${CMAKE_DL_LIBS})
        if(WIN32 AND MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(CRY_PATH_TRACING_NRD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../SDKs/NRD" CACHE PATH "NRD 4.18.0 package prepared by BuildPathTracingNRD.cmake")
            option(OPTION_RENDER_PATH_TRACING_NRD "Enable optional REBLUR and RELAX for live Vulkan" ON)
            set(nrd "${CRY_PATH_TRACING_NRD_ROOT}")
            if(OPTION_RENDER_PATH_TRACING_NRD AND EXISTS "${nrd}/Include/NRD.h")
                foreach(entry NrdTrace NrdSpatial NrdCompose)
                    set(nrd_shader "${CMAKE_CURRENT_BINARY_DIR}/PathTracing${entry}.h")
                    add_custom_command(OUTPUT "${nrd_shader}"
                        COMMAND "${CRY_PATH_TRACING_SPIRV_DXC}" -T cs_6_5 -E ${entry} -O3 -WX -Ges
                            -spirv -fspv-target-env=vulkan1.2 -fvk-use-scalar-layout -I "${nrd}/Shaders"
                            -Fh "${nrd_shader}" -Vn g_PathTracing${entry} "${CMAKE_CURRENT_SOURCE_DIR}/Nrd.hlsl"
                        DEPENDS Nrd.hlsl Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli PathTracing.hlsl "${CRY_PATH_TRACING_SPIRV_DXC}"
                            "${nrd}/Shaders/NRD.hlsli" "${nrd}/Shaders/NRDConfig.hlsli" VERBATIM)
                    target_sources(CryRenderPathTracing PRIVATE "${nrd_shader}")
                endforeach()
                target_sources(CryRenderPathTracing PRIVATE VulkanNrd.inl)
                target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_NRD=1)
                target_include_directories(CryRenderPathTracing PRIVATE "${nrd}/Include")
                foreach(lib NRD ShaderMakeBlob)
                    target_link_libraries(CryRenderPathTracing PRIVATE
                        "${nrd}/Lib/$<IF:$<CONFIG:Debug>,Debug,Release>/${lib}.lib")
                endforeach()
                set(cry_test_nrd TRUE)
                message(STATUS "CryRenderPathTracing: Vulkan NRD REBLUR and RELAX enabled")
            elseif(OPTION_RENDER_PATH_TRACING_NRD)
                message(STATUS "CryRenderPathTracing: optional NRD SDK absent, using the built-in filter")
            endif()
        endif()
        message(STATUS "CryRenderPathTracing: Vulkan Ray Query enabled")
    else()
        message(STATUS "CryRenderPathTracing: Vulkan Ray Query disabled (need KHR headers and SPIR-V DXC)")
    endif()
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    find_package(Threads REQUIRED)
    add_executable(CryPathTracingTest Tests/VulkanSmoke.cpp Tests/LiveScenes.inl)
    target_link_libraries(CryPathTracingTest PRIVATE CryRenderPathTracing Threads::Threads)
    if(cry_test_nrd)
        target_compile_definitions(CryPathTracingTest PRIVATE CRY_TEST_NRD=1)
    endif()
    include(CTest)
    if(BUILD_TESTING)
        option(CRY_PATH_TRACING_TEST_EXPECT_NO_RT "Run the explicit no-Ray-Query fallback contract on this host" OFF)
        if(CRY_PATH_TRACING_TEST_EXPECT_NO_RT)
            add_test(NAME PathTracing.NoRayQuery COMMAND CryPathTracingTest --expect-no-rt)
        else()
            add_test(NAME PathTracing.Live COMMAND CryPathTracingTest)
            set_tests_properties(PathTracing.Live PROPERTIES LABELS "Vulkan;GPU" TIMEOUT 180)
        endif()
    endif()
endif()
