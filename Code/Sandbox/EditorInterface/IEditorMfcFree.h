// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryCore/Platform/platform.h>
#include <CryMath/Cry_Math.h>
#include <CryString/CryString.h>

#if defined(SANDBOX_EXPORTS) && defined(SANDBOX_IMPORTS)
	#error SANDBOX_EXPORTS and SANDBOX_IMPORTS cannot be defined at the same time
#endif

#if defined(SANDBOX_EXPORTS)
	#if defined(_MSC_VER)
		#define EDITOR_MFC_FREE_API __declspec(dllexport)
	#elif defined(__GNUC__) || defined(__clang__)
		#define EDITOR_MFC_FREE_API __attribute__((visibility("default")))
	#else
		#define EDITOR_MFC_FREE_API
	#endif
#elif defined(SANDBOX_IMPORTS)
	#if defined(_MSC_VER)
		#define EDITOR_MFC_FREE_API __declspec(dllimport)
	#elif defined(__GNUC__) || defined(__clang__)
		#define EDITOR_MFC_FREE_API __attribute__((visibility("default")))
	#else
		#define EDITOR_MFC_FREE_API
	#endif
#else
	#define EDITOR_MFC_FREE_API
#endif

class IPostRenderer;
class CPakFile;
struct IEquipmentSystemInterface;

//! Narrow, ABI-stable bridges for editor plugins that must not include the
//! concrete MFC-bound editor implementation. These functions do not add slots
//! to IEditor, IViewportManager, or CViewManager.
namespace EditorMfcFree
{

EDITOR_MFC_FREE_API IEquipmentSystemInterface* GetEquipmentSystem();
EDITOR_MFC_FREE_API void UnregisterDeprecatedPropertyEditor(int propertyType);

//! Opens the Flow Graph that owns the named Smart Object AI action without
//! exposing the legacy HyperGraph implementation to MFC-free plugins.
EDITOR_MFC_FREE_API bool OpenSmartObjectAction(const char* actionName);

//! Returns the active game-export path and pak writer without exposing the
//! legacy CGameExporter implementation to MFC-free plugins.
EDITOR_MFC_FREE_API bool TryGetCurrentGameExportContext(string& levelPakPath, CPakFile*& pPakFile);

//! Viewport bridges are editor/UI-thread only.
EDITOR_MFC_FREE_API bool TryGetGameViewportViewTM(Matrix34& viewTM);
EDITOR_MFC_FREE_API bool TryGetActiveViewportViewTM(Matrix34& viewTM);
EDITOR_MFC_FREE_API bool SetActiveViewportViewTM(const Matrix34& viewTM);

//! On success the viewport retains one reference to pPostRenderer. Callers must
//! retain their own reference until after RemoveGameViewportPostRenderer returns;
//! this keeps the object alive if the registered viewport is closed first.
EDITOR_MFC_FREE_API bool AddGameViewportPostRenderer(IPostRenderer* pPostRenderer);

//! Removes pPostRenderer from whichever live viewport owns it. The function may
//! return false when that viewport was already destroyed and released its reference.
EDITOR_MFC_FREE_API bool RemoveGameViewportPostRenderer(IPostRenderer* pPostRenderer);

} // namespace EditorMfcFree

#undef EDITOR_MFC_FREE_API
