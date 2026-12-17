# Opt-in, separate CPU target. Does not change any raster or GI pipeline.
add_library(CryRenderPathTracing STATIC PathTracer.cpp ../../CryCommon/CryRenderer/IPathTracer.h)
target_include_directories(CryRenderPathTracing PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../../CryCommon")
target_compile_features(CryRenderPathTracing PUBLIC cxx_std_17)
set_target_properties(CryRenderPathTracing PROPERTIES FOLDER "CryEngine/Rendering")
if(MSVC)
    target_compile_options(CryRenderPathTracing PRIVATE /EHsc /permissive-)
endif()
