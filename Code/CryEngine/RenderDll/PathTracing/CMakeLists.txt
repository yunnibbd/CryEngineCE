# The CPU implementation can also be compiled on its own by offline tools.
add_library(CryRenderPathTracing STATIC PathTracer.cpp ../../CryCommon/CryRenderer/IPathTracer.h)
target_include_directories(CryRenderPathTracing PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../../CryCommon")
target_compile_features(CryRenderPathTracing PUBLIC cxx_std_17)
set_target_properties(CryRenderPathTracing PROPERTIES FOLDER "CryEngine/Rendering")
if(MSVC)
    target_compile_options(CryRenderPathTracing PRIVATE /EHsc /permissive-)
endif()

option(OPTION_RENDER_PATH_TRACING_DXR "Build the Windows DXR 1.1 inline ray tracing backend" ON)
if(OPTION_RENDER_PATH_TRACING_DXR)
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
        message(WARNING "No Windows SDK dxc found. Path tracing is CPU only.")
    endif()
endif()
