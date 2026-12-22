# A standalone build lets a headless render host exercise the same library.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.16)
    project(CryPathTracing LANGUAGES CXX)
endif()

# The CPU implementation can also be compiled on its own by offline tools.
add_library(CryRenderPathTracing STATIC PathTracer.cpp SkinOptics.h CharacterTransport.h CharacterTransport.hlsli ../../CryCommon/CryRenderer/IPathTracer.h)
target_include_directories(CryRenderPathTracing PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../../CryCommon")
target_compile_features(CryRenderPathTracing PUBLIC cxx_std_17)
set_target_properties(CryRenderPathTracing PROPERTIES FOLDER "CryEngine/Rendering")
if(MSVC)
    target_compile_options(CryRenderPathTracing PRIVATE /EHsc /permissive-)
else()
    target_compile_options(CryRenderPathTracing PRIVATE -fexceptions)
    set_target_properties(CryRenderPathTracing PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

option(OPTION_RENDER_PATH_TRACING_COMPUTE "Enable Win64 SM5 software BVH tracing on GPUs without ray queries" ON)
option(OPTION_RENDER_PATH_TRACING_DXR "Build the Windows DXR 1.1 inline ray tracing backend" ON)
if(WIN32)
    get_filename_component(kits "[HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots;KitsRoot10]" ABSOLUTE)
endif()
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND OPTION_RENDER_PATH_TRACING_COMPUTE)
    find_program(CRY_PATH_TRACING_FXC fxc
        HINTS "${kits}/bin/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}/x64"
              "$ENV{WindowsSdkVerBinPath}/x64" "$ENV{WindowsSdkDir}/bin/$ENV{WindowsSDKVersion}/x64")
    if(CRY_PATH_TRACING_FXC)
        foreach(entry Trace Resolve)
            set(dxbc "${CMAKE_CURRENT_BINARY_DIR}/Software${entry}.h")
            add_custom_command(OUTPUT "${dxbc}"
                COMMAND "${CRY_PATH_TRACING_FXC}" /nologo /T cs_5_0 /E ${entry} /O3 /WX /Ges
                    /Fh "${dxbc}" /Vn g_Software${entry} "${CMAKE_CURRENT_SOURCE_DIR}/Software.hlsl"
                DEPENDS Software.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_FXC}" VERBATIM)
            target_sources(CryRenderPathTracing PRIVATE "${dxbc}")
        endforeach()
        foreach(entry Skin Refit LiveTrace LiveSpatial Resolve Detail Film FilmHDR)
            set(dxbc "${CMAKE_CURRENT_BINARY_DIR}/Compute${entry}.h")
            add_custom_command(OUTPUT "${dxbc}"
                COMMAND "${CRY_PATH_TRACING_FXC}" /nologo /T cs_5_0 /E ${entry} /O3 /WX /Ges
                    /DPT_ENTRY_${entry} /Fh "${dxbc}" /Vn g_Compute${entry} "${CMAKE_CURRENT_SOURCE_DIR}/ComputeLive.hlsl"
                DEPENDS ComputeLive.hlsl SoftwareTraversal.hlsli Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli
                    PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_FXC}" VERBATIM)
            target_sources(CryRenderPathTracing PRIVATE "${dxbc}")
        endforeach()
        target_sources(CryRenderPathTracing PRIVATE ComputeBackend.cpp ComputeBackend.h NativeDxgi.h ComputeLive.inl LiveResolution.h GpuScene.h)
        target_include_directories(CryRenderPathTracing PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
        target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_COMPUTE=1)
        set(cry_test_compute TRUE)
        message(STATUS "CryRenderPathTracing: D3D11 software compute enabled")
    else()
        message(WARNING "No Windows SDK fxc found. Software GPU tracing disabled, retaining CPU fallback.")
    endif()
endif()
if(WIN32 AND OPTION_RENDER_PATH_TRACING_DXR)
    # Use the SDK compiler at build time. No external shader file or DXC DLL is
    # needed in a packaged game, and non-DXR devices retain the CPU backend.
    find_program(CRY_PATH_TRACING_DXC dxc
        HINTS "${kits}/bin/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}/x64"
              "$ENV{WindowsSdkVerBinPath}/x64" "$ENV{WindowsSdkDir}/bin/$ENV{WindowsSDKVersion}/x64")
    if(CRY_PATH_TRACING_DXC)
        set(dxil "${CMAKE_CURRENT_BINARY_DIR}/PathTracingCS.h")
        add_custom_command(OUTPUT "${dxil}"
            COMMAND "${CRY_PATH_TRACING_DXC}" -T cs_6_5 -E Trace -O3 -WX -Ges
                -Fh "${dxil}" -Vn g_PathTracingCS "${CMAKE_CURRENT_SOURCE_DIR}/PathTracing.hlsl"
            DEPENDS PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli VERBATIM)
        foreach(entry Skin LiveTrace LiveSpatial Resolve Detail)
            set(dxr_live "${CMAKE_CURRENT_BINARY_DIR}/Dxr${entry}.h")
            add_custom_command(OUTPUT "${dxr_live}"
                COMMAND "${CRY_PATH_TRACING_DXC}" -T cs_6_5 -E ${entry} -O3 -WX -Ges -DPT_DXR_LIVE=1
                    -Fh "${dxr_live}" -Vn g_Dxr${entry} "${CMAKE_CURRENT_SOURCE_DIR}/Realtime.hlsl"
                DEPENDS Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_DXC}" VERBATIM)
            target_sources(CryRenderPathTracing PRIVATE "${dxr_live}")
        endforeach()
        if(OPTION_RENDER_PATH_TRACING_COMPUTE AND CMAKE_SIZEOF_VOID_P EQUAL 8)
            foreach(entry Skin Refit LiveTrace LiveSpatial Resolve Detail)
                set(software "${CMAKE_CURRENT_BINARY_DIR}/D3D12Compute${entry}.h")
                add_custom_command(OUTPUT "${software}"
                    COMMAND "${CRY_PATH_TRACING_DXC}" -T cs_6_0 -E ${entry} -O3 -WX -Ges -HV 2018
                        -DPT_ENTRY_${entry} -Fh "${software}" -Vn g_D3D12Compute${entry} "${CMAKE_CURRENT_SOURCE_DIR}/ComputeLive.hlsl"
                    DEPENDS ComputeLive.hlsl SoftwareTraversal.hlsli Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli
                        PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_DXC}" VERBATIM)
                target_sources(CryRenderPathTracing PRIVATE "${software}")
            endforeach()
            target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_D3D12_COMPUTE=1)
            message(STATUS "CryRenderPathTracing: D3D12 software compute enabled")
        endif()
        target_sources(CryRenderPathTracing PRIVATE DxrBackend.cpp DxrBackend.h NativeDxgi.h DxrLive.inl LiveFrameState.h "${dxil}")
        target_include_directories(CryRenderPathTracing PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
        target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_DXR=1)
        set(cry_test_dxr TRUE)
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
            DEPENDS PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_SPIRV_DXC}" VERBATIM)
        foreach(entry Skin LiveTrace LiveSpatial Resolve Detail)
            set(live "${CMAKE_CURRENT_BINARY_DIR}/PathTracing${entry}.h")
            add_custom_command(OUTPUT "${live}"
                COMMAND "${CRY_PATH_TRACING_SPIRV_DXC}" -T cs_6_5 -E ${entry} -O3 -WX -Ges
                    -spirv -fspv-target-env=vulkan1.2 -fvk-use-scalar-layout
                    -Fh "${live}" -Vn g_PathTracing${entry} "${CMAKE_CURRENT_SOURCE_DIR}/Realtime.hlsl"
                DEPENDS Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_SPIRV_DXC}" VERBATIM)
            target_sources(CryRenderPathTracing PRIVATE "${live}")
        endforeach()
        if(OPTION_RENDER_PATH_TRACING_COMPUTE)
            foreach(entry Skin Refit LiveTrace LiveSpatial Resolve Detail)
                set(software "${CMAKE_CURRENT_BINARY_DIR}/VulkanCompute${entry}.h")
                add_custom_command(OUTPUT "${software}"
                    COMMAND "${CRY_PATH_TRACING_SPIRV_DXC}" -T cs_6_0 -E ${entry} -O3 -WX -Ges -HV 2018
                        -spirv -fspv-target-env=vulkan1.2 -fvk-use-scalar-layout
                        -fvk-u-shift 16 0 -fvk-b-shift 32 0 -DPT_ENTRY_${entry}
                        -Fh "${software}" -Vn g_VulkanCompute${entry} "${CMAKE_CURRENT_SOURCE_DIR}/ComputeLive.hlsl"
                    DEPENDS ComputeLive.hlsl SoftwareTraversal.hlsli Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli
                        PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_SPIRV_DXC}" VERBATIM)
                target_sources(CryRenderPathTracing PRIVATE "${software}")
            endforeach()
            target_sources(CryRenderPathTracing PRIVATE VulkanSoftwareLive.inl)
            target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_VULKAN_COMPUTE=1)
            message(STATUS "CryRenderPathTracing: Vulkan software compute enabled")
        endif()
        target_sources(CryRenderPathTracing PRIVATE VulkanBackend.cpp VulkanBackend.h GpuScene.h "${spv}"
            VulkanRealtime.inl ../../CryCommon/CryRenderer/IRealtimePathTracer.h)
        target_include_directories(CryRenderPathTracing BEFORE PRIVATE
            "${CRY_PATH_TRACING_VULKAN_INCLUDE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
        target_compile_definitions(CryRenderPathTracing PRIVATE CRY_PATH_TRACING_VULKAN=1)
        set(cry_test_vulkan TRUE)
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
                        DEPENDS Nrd.hlsl Realtime.hlsl LiveSampling.hlsli LiveGI.hlsli PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli "${CRY_PATH_TRACING_SPIRV_DXC}"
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
    add_executable(CryPathTracingTest Tests/VulkanSmoke.cpp Tests/LiveScenes.inl Tests/SoftwareTest.inl Tests/CrossBackendTest.inl Tests/SkinMaterialTest.inl Tests/CharacterTransportTest.inl)
    target_link_libraries(CryPathTracingTest PRIVATE CryRenderPathTracing Threads::Threads)
    if(cry_test_compute)
        # Only the standalone validation tool can read back fixed-ray hits.
        set(verify_dx "${CMAKE_CURRENT_BINARY_DIR}/ComputeVerify.h")
        add_custom_command(OUTPUT "${verify_dx}"
            COMMAND "${CRY_PATH_TRACING_FXC}" /nologo /T cs_5_0 /E Verify /O3 /WX /Ges
                /Fh "${verify_dx}" /Vn g_ComputeVerify "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Verify.hlsl"
            DEPENDS Tests/Verify.hlsl ComputeLive.hlsl Realtime.hlsl PathTracing.hlsl CharacterMaterialTypes.hlsli CharacterMaterial.hlsli CharacterTransport.hlsli SkinLighting.hlsli
                SoftwareTraversal.hlsli LiveGI.hlsli LiveSampling.hlsli "${CRY_PATH_TRACING_FXC}" VERBATIM)
        target_sources(CryRenderPathTracing PRIVATE "${verify_dx}")
        target_compile_definitions(CryRenderPathTracing PUBLIC CRY_PATH_TRACING_TEST_RAYS=1)
    endif()
    if(cry_test_nrd)
        target_compile_definitions(CryPathTracingTest PRIVATE CRY_TEST_NRD=1)
    endif()
    if(cry_test_vulkan AND (WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux") AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        target_compile_definitions(CryRenderPathTracing PUBLIC CRY_PATH_TRACING_TEST_NATIVE_QUEUE=1)
    endif()
    include(CTest)
    if(BUILD_TESTING)
        add_test(NAME PathTracing.SkinCPU COMMAND CryPathTracingTest --skin-cpu)
        add_test(NAME PathTracing.OpticsCPU COMMAND CryPathTracingTest --optics-cpu)
        set_tests_properties(PathTracing.OpticsCPU PROPERTIES LABELS "CPU;Optics" TIMEOUT 180)
        set_tests_properties(PathTracing.SkinCPU PROPERTIES LABELS "CPU;Skin" TIMEOUT 180)
        option(CRY_PATH_TRACING_TEST_EXPECT_NO_RT "Run the explicit no-Ray-Query fallback contract on this host" OFF)
        option(CRY_PATH_TRACING_TEST_COMPUTE "Require a physical D3D11 compute adapter in tests" OFF)
        if(CRY_PATH_TRACING_TEST_COMPUTE)
            add_test(NAME PathTracing.SoftwareGPU COMMAND CryPathTracingTest --compute)
            set_tests_properties(PathTracing.SoftwareGPU PROPERTIES LABELS "Compute;GPU" TIMEOUT 180)
            add_test(NAME PathTracing.SkinCompute COMMAND CryPathTracingTest --skin-compute)
            add_test(NAME PathTracing.OpticsCompute COMMAND CryPathTracingTest --optics-compute)
            set_tests_properties(PathTracing.OpticsCompute PROPERTIES LABELS "Compute;GPU;Optics" TIMEOUT 240)
            set_tests_properties(PathTracing.SkinCompute PROPERTIES LABELS "Compute;GPU;Skin" TIMEOUT 180)
        endif()
        if(NOT cry_test_compute AND NOT cry_test_dxr AND NOT cry_test_vulkan)
            add_test(NAME PathTracing.CPUOnly COMMAND CryPathTracingTest --expect-cpu)
        endif()
        if(CRY_PATH_TRACING_TEST_EXPECT_NO_RT OR NOT cry_test_vulkan)
            add_test(NAME PathTracing.NoRayQuery COMMAND CryPathTracingTest --expect-no-rt)
        else()
            add_test(NAME PathTracing.Live COMMAND CryPathTracingTest)
            set_tests_properties(PathTracing.Live PROPERTIES LABELS "Vulkan;GPU" TIMEOUT 180)
            add_test(NAME PathTracing.SkinVulkan COMMAND CryPathTracingTest --skin-vulkan)
            add_test(NAME PathTracing.OpticsVulkan COMMAND CryPathTracingTest --optics-vulkan)
            set_tests_properties(PathTracing.OpticsVulkan PROPERTIES LABELS "Vulkan;GPU;Optics" TIMEOUT 180)
            set_tests_properties(PathTracing.SkinVulkan PROPERTIES LABELS "Vulkan;GPU;Skin" TIMEOUT 180)
        endif()
    endif()
endif()
