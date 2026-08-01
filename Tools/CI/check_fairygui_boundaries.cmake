cmake_minimum_required(VERSION 3.14)

if(NOT DEFINED FAIRYGUI_ROOT OR NOT IS_DIRECTORY "${FAIRYGUI_ROOT}")
	message(FATAL_ERROR "FAIRYGUI_ROOT must name Code/CryPlugins/CryFairyGUI")
endif()

file(GLOB_RECURSE FAIRYGUI_CORE_FILES LIST_DIRECTORIES FALSE
	"${FAIRYGUI_ROOT}/Format/*.h"
	"${FAIRYGUI_ROOT}/Format/*.cpp"
	"${FAIRYGUI_ROOT}/Runtime/*.h"
	"${FAIRYGUI_ROOT}/Runtime/*.cpp")

set(FORBIDDEN_PATTERNS
	"#[ \t]*include[ \t]*[<\"][^>\"]*(CryRenderer|RenderDll|d3d|dxgi|vulkan|windows\\.h|afx|atl|Qt)[^>\"]*[>\"]"
	"(^|[^A-Za-z0-9_])gEnv([^A-Za-z0-9_]|$)"
	"(^|[^A-Za-z0-9_])gcpRendD3D([^A-Za-z0-9_]|$)"
	"(^|[^A-Za-z0-9_])gRenDev([^A-Za-z0-9_]|$)"
	"(^|[^A-Za-z0-9_])(IFlashPlayer|CSFRenderer|GFx|Scaleform)([^A-Za-z0-9_]|$)")

set(VIOLATIONS "")
foreach(FILE_PATH IN LISTS FAIRYGUI_CORE_FILES)
	file(READ "${FILE_PATH}" CONTENT)
	foreach(PATTERN IN LISTS FORBIDDEN_PATTERNS)
		string(REGEX MATCH "${PATTERN}" MATCHED "${CONTENT}")
		if(MATCHED)
			file(RELATIVE_PATH RELATIVE_FILE "${FAIRYGUI_ROOT}" "${FILE_PATH}")
			list(APPEND VIOLATIONS "${RELATIVE_FILE}: ${MATCHED}")
		endif()
	endforeach()
endforeach()

get_filename_component(REPOSITORY_ROOT "${FAIRYGUI_ROOT}/../../.." ABSOLUTE)
set(UI2D_INTEGRATION_FILES
	"${REPOSITORY_ROOT}/Code/CryEngine/RenderDll/Common/UI2D/UI2DRenderer.h"
	"${REPOSITORY_ROOT}/Code/CryEngine/RenderDll/Common/UI2D/UI2DRenderer.cpp"
	"${REPOSITORY_ROOT}/Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/UI2DStage.h"
	"${REPOSITORY_ROOT}/Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/UI2DStage.cpp")
set(UI2D_FORBIDDEN_PATTERNS
	"(^|[^A-Za-z0-9_])gcpRendD3D([^A-Za-z0-9_]|$)"
	"(^|[^A-Za-z0-9_])gRenDev([^A-Za-z0-9_]|$)"
	"GetUI2DRendererInternal"
	"#[ \\t]*include[ \\t]*[<\"][^>\"]*DriverD3D\\.h[>\"]")
foreach(FILE_PATH IN LISTS UI2D_INTEGRATION_FILES)
	if(NOT EXISTS "${FILE_PATH}")
		message(FATAL_ERROR "Missing UI2D integration file: ${FILE_PATH}")
	endif()
	file(READ "${FILE_PATH}" CONTENT)
	foreach(PATTERN IN LISTS UI2D_FORBIDDEN_PATTERNS)
		string(REGEX MATCH "${PATTERN}" MATCHED "${CONTENT}")
		if(MATCHED)
			file(RELATIVE_PATH RELATIVE_FILE "${REPOSITORY_ROOT}" "${FILE_PATH}")
			list(APPEND VIOLATIONS "${RELATIVE_FILE}: ${MATCHED}")
		endif()
	endforeach()
endforeach()

set(UI2D_SHADER "${REPOSITORY_ROOT}/Engine/Shaders/HWScripts/CryFX/UI2D.cfx")
if(NOT EXISTS "${UI2D_SHADER}")
	message(FATAL_ERROR "Missing backend-independent UI2D shader: ${UI2D_SHADER}")
endif()
file(READ "${UI2D_SHADER}" UI2D_SHADER_CONTENT)
foreach(TECHNIQUE IN ITEMS UI_RGBA UI_Alpha UI_SDFText UI_MaskWrite UI_Composite)
	string(FIND "${UI2D_SHADER_CONTENT}" "technique ${TECHNIQUE}" TECHNIQUE_POSITION)
	if(TECHNIQUE_POSITION EQUAL -1)
		list(APPEND VIOLATIONS "Engine/Shaders/HWScripts/CryFX/UI2D.cfx: missing ${TECHNIQUE}")
	endif()
endforeach()
foreach(SOFT_CLIP_SYMBOL IN ITEMS UI_SoftClipRectangle UI_SoftClipSoftness UI2DSoftClipCoverage)
	string(FIND "${UI2D_SHADER_CONTENT}" "${SOFT_CLIP_SYMBOL}" SOFT_CLIP_POSITION)
	if(SOFT_CLIP_POSITION EQUAL -1)
		list(APPEND VIOLATIONS "Engine/Shaders/HWScripts/CryFX/UI2D.cfx: missing ${SOFT_CLIP_SYMBOL}")
	endif()
endforeach()
file(READ "${REPOSITORY_ROOT}/Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/UI2DStage.cpp" UI2D_STAGE_CONTENT)
if(UI2D_STAGE_CONTENT MATCHES "Unsupported(Composite|RenderTarget|ColorSpace)|Offscreen render targets are not available|commands were skipped")
	list(APPEND VIOLATIONS "Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/UI2DStage.cpp: UI2D capability is still explicitly skipped")
endif()
string(FIND "${UI2D_STAGE_CONTENT}" "Compile(m_renderPass) == CRenderPrimitive::eDirty_None" UI2D_COMPILE_CHECK)
if(UI2D_COMPILE_CHECK EQUAL -1)
	list(APPEND VIOLATIONS "Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/UI2DStage.cpp: successful primitive compilation is not checked against eDirty_None")
endif()
foreach(SOFT_CLIP_SYMBOL IN ITEMS SUICommandConstants UI_SoftClipRectangle UI_SoftClipSoftness)
	string(FIND "${UI2D_STAGE_CONTENT}" "${SOFT_CLIP_SYMBOL}" SOFT_CLIP_POSITION)
	if(SOFT_CLIP_POSITION EQUAL -1)
		list(APPEND VIOLATIONS "Code/CryEngine/RenderDll/XRenderD3D9/GraphicsPipeline/UI2DStage.cpp: missing ${SOFT_CLIP_SYMBOL}")
	endif()
endforeach()

set(FAIRYGUI_SYSTEM_INTERFACE "${FAIRYGUI_ROOT}/Interface/IFairyGuiSystem.h")
set(FAIRYGUI_PLUGIN_SOURCE "${FAIRYGUI_ROOT}/Module/CryFairyGuiPlugin.cpp")
file(READ "${FAIRYGUI_SYSTEM_INTERFACE}" FAIRYGUI_SYSTEM_INTERFACE_CONTENT)
file(READ "${FAIRYGUI_PLUGIN_SOURCE}" FAIRYGUI_PLUGIN_CONTENT)
foreach(DIAGNOSTIC_SYMBOL IN ITEMS SFairyGuiRuntimeStats GetRuntimeStats SubmitImeEvent EFairyGuiImeEventType)
	string(FIND "${FAIRYGUI_SYSTEM_INTERFACE_CONTENT}" "${DIAGNOSTIC_SYMBOL}" DIAGNOSTIC_POSITION)
	if(DIAGNOSTIC_POSITION EQUAL -1)
		list(APPEND VIOLATIONS "Code/CryPlugins/CryFairyGUI/Interface/IFairyGuiSystem.h: missing ${DIAGNOSTIC_SYMBOL}")
	endif()
endforeach()
string(FIND "${FAIRYGUI_PLUGIN_CONTENT}" "fgui_stats" DIAGNOSTIC_COMMAND_POSITION)
if(DIAGNOSTIC_COMMAND_POSITION EQUAL -1)
	list(APPEND VIOLATIONS "Code/CryPlugins/CryFairyGUI/Module/CryFairyGuiPlugin.cpp: missing fgui_stats diagnostics command")
endif()

set(RENDER_THREAD_FILE "${REPOSITORY_ROOT}/Code/CryEngine/RenderDll/Common/RenderThread.cpp")
file(READ "${RENDER_THREAD_FILE}" RENDER_THREAD_CONTENT)
string(REGEX MATCH "(gcpRendD3D|gRenDev)[^\n]*(UI2D|ui2D)|GetUI2DRendererInternal" RENDER_THREAD_MATCH "${RENDER_THREAD_CONTENT}")
if(RENDER_THREAD_MATCH)
	list(APPEND VIOLATIONS "Code/CryEngine/RenderDll/Common/RenderThread.cpp: ${RENDER_THREAD_MATCH}")
endif()

if(VIOLATIONS)
	list(JOIN VIOLATIONS "\n  " VIOLATION_TEXT)
	message(FATAL_ERROR "FairyGUI Format/Runtime boundary violation(s):\n  ${VIOLATION_TEXT}")
endif()

list(LENGTH FAIRYGUI_CORE_FILES FILE_COUNT)
message(STATUS "FairyGUI Format/Runtime and UI2D integration boundary check passed (${FILE_COUNT} core files)")
