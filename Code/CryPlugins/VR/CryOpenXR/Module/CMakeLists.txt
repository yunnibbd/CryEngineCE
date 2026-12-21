find_path(CRY_OPENXR_INCLUDE_DIR openxr/openxr.h
    HINTS "${CRY_OPENXR_SDK_ROOT}/include" NO_DEFAULT_PATH)
if(NOT CRY_OPENXR_INCLUDE_DIR)
    message(FATAL_ERROR "PLUGIN_VR_OPENXR requires the Khronos OpenXR SDK. Set CRY_OPENXR_SDK_ROOT to its root.")
endif()

start_sources()
sources_platform(ALL)
add_sources("NoUberFile" SOURCE_GROUP "OpenXR" "StdAfx.cpp" "OpenXRPlugin.cpp" "OpenXRDevice.cpp")
add_sources("NoUberFile" SOURCE_GROUP "Headers" "StdAfx.h" "OpenXRDevice.h" "resource.h")
end_sources()

CryEngineModule(CryOpenXR PCH "StdAfx.cpp" SOLUTION_FOLDER "CryPlugins")
target_include_directories(${THIS_PROJECT} PRIVATE "${CRYENGINE_DIR}/Code/CryEngine/CryCommon" "${CRY_OPENXR_INCLUDE_DIR}")
target_link_libraries(${THIS_PROJECT} PRIVATE d3d11 dxgi)
if(CRY_OPENXR_LOADER)
    add_custom_command(TARGET ${THIS_PROJECT} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CRY_OPENXR_LOADER}" "$<TARGET_FILE_DIR:${THIS_PROJECT}>/openxr_loader.dll")
endif()
