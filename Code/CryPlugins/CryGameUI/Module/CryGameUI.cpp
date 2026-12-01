#include "StdAfx.h"
#include "Canvas/Canvas.h"
#include "Rendering/CanvasRenderer.h"
#include "Text/UnicodeGraphemes.h"
#include "Rendering/WorldCanvas.h"

#if CRY_PLATFORM_WINDOWS
#include <CryCore/Platform/CryWindows.h>
#include <CrySystem/IImeManager.h>
#include <CrySystem/IWindowMessageHandler.h>
#include <imm.h>
#include "Text/WindowsImeCandidates.h"
#elif CRY_PLATFORM_LINUX || CRY_PLATFORM_MAC
#include <SDL.h>
#endif
#include <CryCore/Platform/platform_impl.inl>
#include <CryInput/IHardwareMouse.h>
#include <CryInput/IInput.h>
#include <CryMath/Cry_Camera.h>
#include <CryRenderer/IRenderer.h>
#include <CryString/CryPath.h>
#include <CryString/UnicodeFunctions.h>
#include <CrySystem/ConsoleRegistration.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/IConsole.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace Cry::GameUI
{
namespace
{
EAccessibleRole AccessibleRole(EElementType type)
{
	switch (type)
	{
	case EElementType::Label:        return EAccessibleRole::Text;
	case EElementType::Button:       return EAccessibleRole::Button;
	case EElementType::ToggleButton: return EAccessibleRole::Toggle;
	case EElementType::ProgressBar:  return EAccessibleRole::Progress;
	case EElementType::TextField:    return EAccessibleRole::Edit;
	case EElementType::List:         return EAccessibleRole::List;
	case EElementType::Slider:       return EAccessibleRole::Slider;
	case EElementType::Dropdown:     return EAccessibleRole::ComboBox;
	case EElementType::Tabs:         return EAccessibleRole::Tabs;
	case EElementType::Scrollbar:    return EAccessibleRole::Scrollbar;
	case EElementType::Image:        return EAccessibleRole::Image;
	default:                         return EAccessibleRole::Group;
	}
}

string ResolveProjectAsset(const char* path)
{
	ICryPak* pak = gEnv->pCryPak;
	if (!pak || !*path || *path == '%' || *path == '.' || !PathUtil::IsRelativePath(path))
		return path;

	const string folder = PathUtil::ToUnixPath(string(pak->GetGameFolder()));
	if (folder.empty() || !PathUtil::IsRelativePath(folder.c_str()))
		return path;
	const string prefix = PathUtil::AddSlash(folder);
	const string relative = PathUtil::ToUnixPath(string(path));
	const string projectPath = strnicmp(relative.c_str(), prefix.c_str(), prefix.length()) == 0
		? string("./") + relative : string("./") + prefix + relative;
	return pak->IsFileExist(projectPath.c_str()) ? projectPath : string(path);
}

bool WriteClipboard(const string& text)
{
#if CRY_PLATFORM_WINDOWS
	const HWND window = static_cast<HWND>(gEnv->pRenderer ? gEnv->pRenderer->GetHWND() : nullptr);
	if (!window || !OpenClipboard(window))
		return false;
	std::wstring wide;
	Unicode::Convert(wide, text);
	const size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
	HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
	bool written = false;
	if (memory)
	{
		if (void* dest = GlobalLock(memory))
		{
			std::memcpy(dest, wide.c_str(), bytes);
			GlobalUnlock(memory);
			written = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory);
		}
		if (!written)
			GlobalFree(memory);
	}
	CloseClipboard();
	return written;
#elif CRY_PLATFORM_LINUX || CRY_PLATFORM_MAC
	return SDL_SetClipboardText(text.c_str()) == 0;
#else
	return false;
#endif
}

bool ReadClipboard(string& text)
{
#if CRY_PLATFORM_WINDOWS
	const HWND window = static_cast<HWND>(gEnv->pRenderer ? gEnv->pRenderer->GetHWND() : nullptr);
	if (!window || !OpenClipboard(window))
		return false;
	bool read = false;
	if (HANDLE memory = GetClipboardData(CF_UNICODETEXT))
	{
		if (const wchar_t* data = static_cast<const wchar_t*>(GlobalLock(memory)))
		{
			const size_t count = std::min(static_cast<size_t>(GlobalSize(memory)) / sizeof(wchar_t), MaxTextBytes + 1);
			const wchar_t* end = std::find(data, data + count, L'\0');
			if (end != data + count)
			{
				Unicode::Convert(text, data, end);
				read = true;
			}
			GlobalUnlock(memory);
		}
	}
	CloseClipboard();
#elif CRY_PLATFORM_LINUX || CRY_PLATFORM_MAC
	char* data = SDL_GetClipboardText();
	const bool read = data && *data && std::strlen(data) <= MaxTextBytes;
	if (read)
		text = data;
	SDL_free(data);
#else
	const bool read = false;
#endif
	text.replace('\r', ' ').replace('\n', ' ').replace('\t', ' ');
	return read && !text.empty();
}

Vec2 LauncherClientSize(const Vec2& fallback)
{
#if CRY_PLATFORM_WINDOWS
	RECT bounds = {};
	if (gEnv->pRenderer && GetClientRect(static_cast<HWND>(gEnv->pRenderer->GetHWND()), &bounds))
		return Vec2(static_cast<float>(bounds.right - bounds.left), static_cast<float>(bounds.bottom - bounds.top));
#endif
	return fallback;
}
}

class CCryGameUI final : public ICryGameUI, public ISystemEventListener, public IHardwareMouseEventListener, public IInputEventListener
#if CRY_PLATFORM_WINDOWS
                      , public IWindowMessageHandler
#endif
{
public:
	CRYINTERFACE_BEGIN()
	CRYINTERFACE_ADD(ICryGameUI)
	CRYINTERFACE_ADD(Cry::IEnginePlugin)
	CRYINTERFACE_END()

	CRYGENERATE_SINGLETONCLASS_GUID(CCryGameUI, "CryGameUI", "ebcc72f1-9ca2-4db2-8c87-891bfbb04d36"_cry_guid)

	~CCryGameUI() override
	{
		Stop();
		if (m_surfaceRegistered)
			UnregisterCanvasSurface();
		if (gEnv && gEnv->pSystem)
			gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
		if (m_startupCanvas && gEnv && gEnv->pConsole)
		{
			gEnv->pConsole->UnregisterVariable(StartupCanvasCVar);
			gEnv->pConsole->UnregisterVariable("ui_gameui_world_cursor");
			gEnv->pConsole->UnregisterVariable("ui_gameui_text_scale");
			gEnv->pConsole->UnregisterVariable("ui_gameui_high_contrast");
			gEnv->pConsole->UnregisterVariable("ui_gameui_reduce_motion");
			gEnv->pConsole->UnregisterVariable("ui_gameui_locale");
			gEnv->pConsole->RemoveCommand("ui_gameui_stats");
			gEnv->pConsole->RemoveCommand("ui_gameui_inspect");
#if !defined(_RELEASE)
			gEnv->pConsole->RemoveCommand("ui_gameui_spawn_surface");
			gEnv->pConsole->RemoveCommand("ui_gameui_fill_list");
			gEnv->pConsole->RemoveCommand("ui_gameui_gamepad");
			gEnv->pConsole->RemoveCommand("ui_gameui_trace");
			gEnv->pConsole->RemoveCommand("ui_gameui_snapshot");
#endif
		}
	}

	bool Initialize(SSystemGlobalEnvironment& env, const SSystemInitParams&) override
	{
		if (env.IsDedicated())
			return true;
		if (env.pConsole)
		{
			m_startupCanvas = REGISTER_STRING(StartupCanvasCVar, "", VF_NULL,
				"Project-relative .uicanvas to display when the standalone Launcher runs.");
			m_worldCursor = REGISTER_INT("ui_gameui_world_cursor", 0, VF_NULL,
				"Enable hardware mouse interaction with Game UI Canvas Surface components.");
			m_textScale = REGISTER_FLOAT("ui_gameui_text_scale", 1.0f, VF_NULL, "Multiplier for game UI text size.");
			m_highContrast = REGISTER_INT("ui_gameui_high_contrast", 0, VF_NULL, "Increase game UI contrast.");
			m_reduceMotion = REGISTER_INT("ui_gameui_reduce_motion", 0, VF_NULL, "Skip motion in game UI transitions.");
			REGISTER_STRING("ui_gameui_locale", "", VF_NULL, "Override the game UI locale. Empty follows the project language.");
			REGISTER_COMMAND("ui_gameui_stats", DumpCanvasStats, VF_NULL,
				"Report CPU time, draw commands and visible rows for rendered canvases.");
#if !defined(_RELEASE)
			REGISTER_COMMAND("ui_gameui_inspect", DumpNodeInspection, VF_NULL, "Inspect a live UI node: ui_gameui_inspect <id>");
			REGISTER_COMMAND("ui_gameui_trace", SetDebugTrace, VF_NULL, "Record input and actions: ui_gameui_trace <canvasId> <0|1>");
			REGISTER_COMMAND("ui_gameui_snapshot", DumpDebugSnapshot, VF_NULL, "List canvases or dump a live tree: ui_gameui_snapshot [canvasId]");
			REGISTER_COMMAND("ui_gameui_spawn_surface", SpawnCanvasSurface, VF_NULL,
				"Place a world-space Game UI surface in front of the current camera. Usage: ui_gameui_spawn_surface path.uicanvas");
			REGISTER_COMMAND("ui_gameui_fill_list", FillList, VF_NULL,
				"Populate a list with sample rows. Usage: ui_gameui_fill_list element count");
			REGISTER_COMMAND("ui_gameui_gamepad", PostGamepadPress, VF_NULL,
				"Send a test gamepad press through CryInput. Usage: ui_gameui_gamepad start|up|down|a");
#endif
		}
		env.pSystem->GetISystemEventDispatcher()->RegisterListener(this, "CryGameUI");
		EnableUpdate(EUpdateStep::BeforeRender, true);
		return true;
	}

	void OnSystemEvent(ESystemEvent event, UINT_PTR value, UINT_PTR) override
	{
		if (event == ESYSTEM_EVENT_REGISTER_SCHEMATYC_ENV && !m_surfaceRegistered)
		{
			RegisterCanvasSurface();
			m_surfaceRegistered = gEnv->pSchematyc != nullptr;
		}
		else if (event == ESYSTEM_EVENT_EDITOR_GAME_MODE_CHANGED && gEnv->IsEditor())
		{
			if (!value)
			{
				HandlePointer(LauncherCanvas(), EPointerEvent::Cancel, Vec2(ZERO));
				RouteViewportPointer(m_activeViewport, EPointerEvent::Cancel, Vec2(ZERO));
				HandleWorldPointer(EPointerEvent::Cancel, Vec3(ZERO), Vec3(ZERO), 0);
				ReleaseCanvasSurfaces(*this);
			}
			UpdateMouseListener();
		}
		else if (event == ESYSTEM_EVENT_CHANGE_FOCUS && !value)
		{
			HandlePointer(LauncherCanvas(), EPointerEvent::Cancel, Vec2(ZERO));
			RouteViewportPointer(m_activeViewport, EPointerEvent::Cancel, Vec2(ZERO));
			HandleWorldPointer(EPointerEvent::Cancel, Vec3(ZERO), Vec3(ZERO), 0);
		}
		else if (event == ESYSTEM_EVENT_FULL_SHUTDOWN || event == ESYSTEM_EVENT_FAST_SHUTDOWN)
		{
			EnableUpdate(EUpdateStep::BeforeRender, false);
			Stop();
		}
	}

	void UpdateBeforeRender() override
	{
		const bool playing = !gEnv->IsEditor() || gEnv->IsEditorGameMode();
		const char* path = m_startupCanvas ? m_startupCanvas->GetString() : "";
		if (playing && m_requestedPath != path)
		{
			m_requestedPath = path;
			const CanvasId next = m_requestedPath.empty() ? 0 : CreateCanvas(path);
			if (next || m_requestedPath.empty())
			{
				DestroyCanvas(m_launcherCanvas);
				m_launcherCanvas = next;
			}
		}
		UpdateMouseListener();
		DispatchCanvasActions();
#if CRY_PLATFORM_LINUX || CRY_PLATFORM_MAC
		UpdateTextInput(playing);
#endif
		IRenderer* const renderer = gEnv->pRenderer;
		IUIRenderer* const ui = renderer ? renderer->GetUIRenderer() : nullptr;
		SUIDisplayContext output;
		if (ui && ui->GetActiveDisplayContext(output))
		{
			m_windowSize = LauncherClientSize(Vec2(static_cast<float>(output.width), static_cast<float>(output.height)));
			m_activeViewport = output.id;
			RenderCanvasSurfaces(*this, *renderer, *ui, output);
			RenderScreen(RoutedViewport(output.id), m_windowSize, output, playing ? LauncherCanvas() : 0);
		}
	}

	CanvasId CreateCanvas(const char* assetPath) override
	{
		if (!assetPath || !*assetPath)
			return 0;
		const std::string source(ResolveProjectAsset(assetPath).c_str());
		for (auto it = m_assets.begin(); it != m_assets.end();)
			it = it->second.expired() ? m_assets.erase(it) : std::next(it);
		if (auto found = m_assets.find(source); found != m_assets.end())
			if (auto loaded = found->second.lock())
				return InsertCanvas(std::move(loaded));
		auto definition = std::make_shared<SCanvasDefinition>();
		SAssetDiagnostic diagnostic;
		if (!Compile(gEnv->pSystem->LoadXmlFromFile(source.c_str()), source.c_str(), *definition, diagnostic))
		{
			CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING, "[CryGameUI] %s:%d [%s.%s] %s",
				diagnostic.path.c_str(), diagnostic.line, diagnostic.node.c_str(), diagnostic.property.c_str(), diagnostic.message.c_str());
			return 0;
		}
		m_assets[source] = definition;
		const CanvasId id = InsertCanvas(std::move(definition));
		string archive;
		if (FILE* file = gEnv->pCryPak ? gEnv->pCryPak->FOpen(source.c_str(), "rb", ICryPak::FOPEN_HINT_QUIET) : nullptr)
		{
			if (const char* path = gEnv->pCryPak->GetFileArchivePath(file))
				archive = path;
			gEnv->pCryPak->FClose(file);
		}
		CryLogAlways("[CryGameUI] Opened %s (instance %llu, %s)", source.c_str(), static_cast<unsigned long long>(id),
			archive.empty() ? "loose" : archive.c_str());
		return id;
	}

	CanvasId CreateCanvas(const XmlNodeRef& document) override
	{
		auto definition = std::make_shared<SCanvasDefinition>();
		SAssetDiagnostic diagnostic;
		return Compile(document, "", *definition, diagnostic) ? InsertCanvas(std::move(definition)) : 0;
	}

	bool VisitAssetDiagnostic(const XmlNodeRef& document, const char* path,
	                          TResultVisitor<SAssetDiagnostic> visitor, void* context) const override
	{
		SAssetDiagnostic diagnostic;
		SCanvasDefinition definition;
		const bool valid = document && document->isTag("Styles") ? ValidateStyleSheet(document, path, diagnostic)
			: Compile(document, path, definition, diagnostic);
		if (!valid && visitor)
			visitor(diagnostic, context);
		return valid;
	}

	void DestroyCanvas(CanvasId canvas) override
	{
		for (auto it = m_viewports.begin(); it != m_viewports.end();)
		{
			const uint64 viewport = it->first;
			++it;
			RemoveViewportLayer(viewport, canvas);
		}
		m_canvases.erase(canvas);
		if (canvas && m_gameplayCanvas == canvas)
			SetLauncherCanvas(0, false);
	}

	bool RenderCanvas(CanvasId canvas, const Vec2& clientSize, const SUIDisplayContext& output,
	                  TUIRenderTargetHandle target = 0) override
	{
		IRenderer* const renderer = gEnv->pRenderer;
		IUIRenderer* const ui = renderer ? renderer->GetUIRenderer() : nullptr;
		SCanvas* const instance = PreparePresentation(canvas);
		return ui && instance && m_renderer.Render(*instance, clientSize, renderer, *ui, output, target);
	}

#if CRY_PLATFORM_WEB
	bool RenderWebScreen(const Vec2& clientSize, const SUIDisplayContext& output, IUIRenderer& renderer) override
	{
		m_windowSize = clientSize;
		m_activeViewport = output.id;
		return RenderScreen(RoutedViewport(output.id), clientSize, output, LauncherCanvas(), &renderer);
	}

	CanvasId GetWebTextInputRect(Vec2& position, Vec2& size) const override
	{
		if (gEnv->pConsole && gEnv->pConsole->IsOpened())
			return 0;
		const CanvasId canvas = TextInputCanvas();
		return GetTextInputRect(canvas, position, size) ? canvas : 0;
	}
#endif

	bool HandlePointer(CanvasId canvas, EPointerEvent event, const Vec2& position) override
	{
		return HandleCanvasPointer(canvas, event, position, gEnv->pInput && (gEnv->pInput->GetModifiers() & eMM_Shift));
	}

	bool HandleCanvasPointer(CanvasId canvas, EPointerEvent event, const Vec2& position, bool extendSelection)
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return false;

		const SElement* activated = nullptr;
		SCanvas& instance = found->second;
		const bool handled = instance.HandlePointer(event, position, activated, extendSelection);
		if (instance.trace && instance.trace->enabled)
		{
			const char* labels[] = { "Pointer move", "Pointer press", "Pointer release", "Pointer leave", "Pointer cancel", "Context menu" };
			const bool onCanvas = event != EPointerEvent::Leave && event != EPointerEvent::Cancel;
			const int hit = onCanvas && position.IsValid() ? instance.InspectHitTarget(position) : -1;
			if (event != EPointerEvent::Move || hit != instance.trace->lastPointerTarget)
			{
				const char* detail = handled ? "Handled" : "Passed through";
				if (hit < 0 && onCanvas && position.IsValid())
				{
					const int visual = instance.InspectElement(position);
					if (visual >= 0)
						detail = instance.NodeId(visual);
				}
				const size_t eventIndex = static_cast<size_t>(event);
				instance.Trace(eventIndex < CRY_ARRAY_COUNT(labels) ? labels[eventIndex] : "Pointer", hit, detail, position);
			}
			instance.trace->lastPointerTarget = hit;
		}
		if (activated)
		{
			CryLogAlways("[CryGameUI] Activated %s (instance %llu)", activated->id.c_str(),
				static_cast<unsigned long long>(canvas));
		}
		return handled;
	}

	bool HandleKey(CanvasId canvas, EKey key, bool extendSelection = false) override
	{
		SCanvas* instance = Find(canvas);
		if (!instance)
			return false;
		if (instance->trace && instance->trace->enabled)
		{
			stack_string code;
			code.Format("%u", static_cast<unsigned>(key));
			instance->Trace("Key", instance->focus, code.c_str());
		}
		if (key == EKey::Copy || key == EKey::Cut)
		{
			string selected;
			if (!instance->CopySelection(selected))
				return false;
			if (!selected.empty() && WriteClipboard(selected) && key == EKey::Cut)
				instance->HandleKey(EKey::Delete);
			return true;
		}
		if (key == EKey::Paste)
		{
			if (!instance->HasTextFocus() && !instance->IsSearchingDropdown())
				return false;
			string text;
			if (ReadClipboard(text))
				instance->HandleText(text.c_str(), false);
			return true;
		}
		return instance->HandleKey(key, extendSelection);
	}

	bool HandleText(CanvasId canvas, const char* utf8, bool composing) override
	{
		SCanvas* const instance = Find(canvas);
		return instance && instance->HandleText(utf8, composing);
	}

	bool HandleScroll(CanvasId canvas, const Vec2& position, float rows) override
	{
		SCanvas* const instance = Find(canvas);
		return instance && instance->HandleScroll(position, rows);
	}

	bool SetText(CanvasId canvas, const char* element, const char* utf8) override
	{
		SCanvas* const instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || !utf8 || std::strlen(utf8) > (instance->definition.elements[index].multiline ? MaxMultilineTextBytes : MaxTextBytes))
			return false;
		auto& state = instance->states[index];
		if (state.text != utf8)
		{
			std::vector<size_t> offsets;
			if (!GetGraphemeBoundaries(utf8, offsets))
				return false;
			state.text = utf8;
			state.caret = state.selection = state.text.size();
			state.composition.clear();
			state.caretPositions.clear();
			state.multilineCarets.clear();
			state.undoText.clear();
			state.redoText.clear();
			state.inputCaret = {};
			instance->InvalidatePaint();
		}
		return true;
	}

	bool SetValue(CanvasId canvas, const char* element, float value) override
	{
		SCanvas* const instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || !std::isfinite(value) || BindingType(instance->definition.elements[index]) != EBindingType::Number)
			return false;
		instance->SetControlValue(index, value);
		return true;
	}

	bool SetItems(CanvasId canvas, const char* element, const char* const* items, size_t count) override
	{
		if (count > 100000 || (count && !items))
			return false;
		std::vector<SListItem> indexed;
		indexed.reserve(count);
		for (size_t i = 0; i < count; ++i)
			indexed.push_back({ static_cast<uint64>(i + 1), items[i] });
		if (!SetListItems(canvas, element, indexed.data(), indexed.size()))
			return false;
		SCanvas* instance = Find(canvas);
		instance->states[instance->FindElement(element)].scroll = 0.0f;
		return true;
	}

	bool SetListItems(CanvasId canvas, const char* element, const SListItem* items, size_t count) override
	{
		if (count > 100000 || (count && !items))
			return false;
		std::vector<SListEntry> entries;
		entries.reserve(count);
		for (size_t i = 0; i < count; ++i)
			entries.push_back({ items[i].key, items[i].text });
		return SetListEntries(canvas, element, entries.data(), entries.size());
	}

	bool SetListEntries(CanvasId canvas, const char* element, const SListEntry* entries, size_t count) override
	{
		SCanvas* const instance = Find(canvas);
		return instance && instance->SetListEntries(instance->FindElement(element), entries, count);
	}

	bool UpdateListEntry(CanvasId canvas, const char* element, const SListEntry& entry) override
	{
		SCanvas* const instance = Find(canvas);
		return instance && instance->UpdateListEntry(instance->FindElement(element), entry);
	}

	bool SetTreeItemExpanded(CanvasId canvas, const char* element, uint64 key, bool expanded) override
	{
		SCanvas* const instance = Find(canvas);
		return instance && instance->SetTreeItemExpanded(instance->FindElement(element), key, expanded);
	}

	bool PopListAction(CanvasId canvas, SListAction& action) override
	{
		SCanvas* const instance = Find(canvas);
		return instance && instance->PopListAction(action);
	}

	bool PopListActionWithColumn(CanvasId canvas, SListAction& action, string& columnField) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->PopListAction(action, &columnField);
	}

	uint64 GetSelectedListKey(CanvasId canvas, const char* element) const override
	{
		const auto found = m_canvases.find(canvas);
		const int index = found == m_canvases.end() ? -1 : found->second.FindElement(element);
		return index >= 0 ? found->second.states[index].selectedRow : 0;
	}

	bool SetSelectedListKey(CanvasId canvas, const char* element, uint64 key) override
	{
		SCanvas* const instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || instance->definition.elements[index].type != EElementType::List)
			return false;
		SElementState& state = instance->states[index];
		if (key && state.itemIndices.count(key) == 0)
			return false;
		state.selectedRow = key;
		state.selectionAnchor = key;
		state.selectedRows.clear();
		if (key && instance->definition.elements[index].multiSelect)
			state.selectedRows.insert(key);
		instance->InvalidatePaint();
		return true;
	}

	bool SetListFilter(CanvasId canvas, const char* element, const char* filter) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->SetListFilter(instance->FindElement(element), filter);
	}

	size_t GetSelectedListKeys(CanvasId canvas, const char* element, uint64* keys, size_t capacity) const override
	{
		const auto found = m_canvases.find(canvas);
		const int index = found == m_canvases.end() ? -1 : found->second.FindElement(element);
		if (index < 0 || found->second.definition.elements[index].type != EElementType::List)
			return 0;
		const SElementState& state = found->second.states[index];
		if (!found->second.definition.elements[index].multiSelect)
		{
			if (keys && capacity && state.selectedRow)
				keys[0] = state.selectedRow;
			return state.selectedRow ? 1 : 0;
		}
		if (keys && capacity)
			for (const SListItemState& item : state.items)
				if (state.selectedRows.count(item.key))
				{
					*keys++ = item.key;
					if (--capacity == 0)
						break;
				}
		return state.selectedRows.size();
	}

	void SetGroupVisible(CanvasId canvas, const char* group, bool visible) override
	{
		if (SCanvas* instance = Find(canvas))
			instance->SetGroupVisible(group, visible);
	}

	bool SetNodeVisibility(CanvasId canvas, const char* element, ENodeVisibility visibility) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->SetNodeVisibility(instance->FindElement(element), visibility, false);
	}

	bool SetNodePreviewVisibility(CanvasId canvas, const SNodePreviewVisibility* overrides, size_t count) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->SetPreviewVisibility(overrides, count);
	}

	bool SetControlStatePreview(CanvasId canvas, const char* element, EPreviewControlState state) override
	{
		SCanvas* instance = Find(canvas);
		return gEnv->IsEditor() && instance && instance->SetControlStatePreview(instance->FindElement(element), state);
	}

	bool SetCanvasSafeArea(CanvasId canvas, const Vec4* insets) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->SetSafeArea(insets);
	}

	bool RefreshRetainedLayer(CanvasId canvas, const char* element) override
	{
		SCanvas* instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || !instance->definition.elements[index].retainer)
			return false;
		++instance->states[index].layerRefreshRequest;
		instance->InvalidatePaint();
		return true;
	}

	bool SetRange(CanvasId canvas, const char* element, float minimum, float maximum) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->SetRange(instance->FindElement(element), minimum, maximum);
	}

	bool GetRange(CanvasId canvas, const char* element, float& minimum, float& maximum) const override
	{
		const auto found = m_canvases.find(canvas);
		const int index = found == m_canvases.end() ? -1 : found->second.FindElement(element);
		if (index < 0 || !found->second.definition.elements[index].range)
			return false;
		minimum = found->second.states[index].value;
		maximum = found->second.states[index].upperValue;
		return true;
	}

	bool IsCapturingKey(CanvasId canvas) const override
	{
		const auto found = m_canvases.find(canvas);
		return found != m_canvases.end() && found->second.IsCapturingKey();
	}

	bool CaptureNamedKey(CanvasId canvas, const char* name) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->CaptureNamedKey(name);
	}

	bool GetNodeVisibility(CanvasId canvas, const char* element, SNodeVisibility& visibility) override
	{
		SCanvas* instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0)
			return false;
		instance->UpdateLayout();
		visibility = instance->states[index].visibility;
		return true;
	}

	bool VisitNodeVisibility(CanvasId canvas, TNodeVisibilityVisitor visitor, void* context) override
	{
		SCanvas* instance = Find(canvas);
		if (!instance || !visitor)
			return false;
		instance->UpdateLayout();
		for (size_t i = 0; i < instance->states.size(); ++i)
		{
			const string& id = instance->definition.elements[i].id;
			if (!id.empty())
				visitor(id.c_str(), instance->states[i].visibility, context);
		}
		return true;
	}

	uint32 GetNodeVisibilityRevision(CanvasId canvas) const override
	{
		const auto found = m_canvases.find(canvas);
		return found == m_canvases.end() ? 0 : found->second.visibilityRevision;
	}

	bool VisitNodeInspection(CanvasId canvas, const char* id, TResultVisitor<SNodeInspection> visitor, void* context) const override
	{
		const auto found = m_canvases.find(canvas);
		const int index = found == m_canvases.end() ? -1 : found->second.FindElement(id);
		if (index < 0 || !visitor)
			return false;
		SNodeInspection inspection;
		DescribeNode(found->second, index, inspection);
		visitor(inspection, context);
		return true;
	}

	static void DescribeNode(const SCanvas& instance, int index, SNodeInspection& inspection)
	{
		const SElement& item = instance.definition.elements[index];
		const SElementState& state = instance.states[index];
		inspection = {};
		inspection.visibility = state.visibility;
		inspection.asset = item.assetPath;
		inspection.style = item.styleId;
		inspection.binding = item.binding;
		inspection.action = item.action;
		if (instance.ParticipatesInLayout(index))
		{
			const SRect shown = state.geometryTransform.Bounds(state.visualBounds);
			inspection.position = instance.origin + shown.position * instance.scale;
			inspection.size = shown.size * instance.scale;
			inspection.clipPosition = instance.origin + state.visualClip.position * instance.scale;
			inspection.clipSize = state.visualClip.size * instance.scale;
		}
		inspection.focused = instance.focus == index;
		inspection.hovered = instance.hover == index;
		inspection.pressed = instance.pressed == index;
	}

	void SetInputGroup(CanvasId canvas, const char* group) override
	{
		if (SCanvas* instance = Find(canvas))
			instance->SetInputGroup(group);
	}

	bool PushInputGroup(CanvasId canvas, const char* group) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->PushInputGroup(group);
	}

	bool PopInputGroup(CanvasId canvas) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->PopInputGroup();
	}

	bool ConsumeAction(CanvasId canvas, const char* action) override
	{
		SCanvas* const instance = Find(canvas);
		return instance && instance->ConsumeAction(action);
	}

	string PopAction(CanvasId canvas) override
	{
		SCanvas* instance = Find(canvas);
		return instance ? instance->PopAction() : string();
	}

	bool SetActionHandler(CanvasId canvas, TCanvasActionHandler handler, void* context) override
	{
		SCanvas* const instance = Find(canvas);
		if (!instance)
			return false;
		instance->actionHandler = handler;
		instance->actionContext = handler ? context : nullptr;
		return true;
	}

	bool SetTextParameter(CanvasId canvas, const char* element, const char* name, const char* utf8) override
	{
		SCanvas* const instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || !name || !*name || std::strlen(name) > 48 || !utf8 || std::strlen(utf8) > MaxTextBytes)
			return false;
		const size_t valid = std::strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
		std::vector<size_t> graphemes;
		if (name[valid] || !GetGraphemeBoundaries(utf8, graphemes))
			return false;
		auto& parameters = instance->states[index].textParameters;
		const auto parameter = std::find_if(parameters.begin(), parameters.end(), [name](const auto& item) { return item.first == name; });
		if (parameter != parameters.end())
		{
			if (parameter->second == utf8)
				return true;
			parameter->second = utf8;
		}
		else
		{
			if (parameters.size() >= 16)
				return false;
			parameters.emplace_back(name, utf8);
		}
		instance->InvalidatePaint();
		return true;
	}

	bool VisitAccessibleElements(CanvasId canvas, TAccessibleElementVisitor visitor, void* context) override
	{
		SCanvas* const instance = Find(canvas);
		if (!instance || !visitor)
			return false;
		instance->UpdateLayout();
		std::vector<SAccessibleElement> snapshot;
		const string locale = CurrentLocale(*instance);
		for (size_t i = 0; i < instance->states.size(); ++i)
		{
			const SElement& element = instance->definition.elements[i];
			const SElementState& state = instance->states[i];
			const SRect clipped = state.geometryTransform.Bounds(state.visualBounds).Intersect(state.visualClip);
			if (!instance->IsVisible(static_cast<int>(i)) || state.opacity <= 0.0f || clipped.size.x <= 0 || clipped.size.y <= 0)
				continue;
			SAccessibleElement node;
			node.role = AccessibleRole(element.type);
			node.id = element.id;
			for (int parent = element.parent; parent >= 0; parent = instance->definition.elements[parent].parent)
				if (!instance->definition.elements[parent].id.empty())
				{
					node.parentId = instance->definition.elements[parent].id;
					break;
				}
			const string text = ResolveText(locale, element, state);
			if (element.type == EElementType::TextField)
				node.value = text;
			else if (!element.choices.empty())
				node.value = ResolveChoiceLabel(element.choices[state.selected], locale);
			else if (element.type == EElementType::List)
			{
				const auto item = std::find_if(state.items.begin(), state.items.end(), [&state](const auto& row) { return row.key == state.selectedRow; });
				if (item != state.items.end())
					node.value = item->text;
			}
			node.name = ResolveLabel(element.accessibleName, locale);
			if (node.name.empty())
				node.name = element.type != EElementType::TextField && element.choices.empty() && !text.empty() ? text : element.id;
			node.position = instance->origin + clipped.position * instance->scale;
			node.size = clipped.size * instance->scale;
			node.disabled = !instance->IsInteractionEnabled(static_cast<int>(i));
			node.focusable = instance->CanFocus(static_cast<int>(i));
			node.focused = instance->focus == static_cast<int>(i);
			node.checked = state.checked;
			node.expanded = instance->IsDropdownOpen(static_cast<int>(i));
			node.fraction = state.value;
			snapshot.emplace_back(std::move(node));
		}
		for (const auto& node : snapshot)
			visitor(node, context);
		return true;
	}

	bool SetElementPresentation(CanvasId canvas, const char* element, const SElementPresentation& presentation) override
	{
		SCanvas* instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || !presentation.offset.IsValid() || !presentation.size.IsValid()
		    || (!presentation.size.IsZero() && (presentation.size.x <= 0 || presentation.size.y <= 0))
		    || !std::isfinite(presentation.opacity) || !std::isfinite(presentation.rotationDegrees)
		    || !std::isfinite(presentation.scale) || presentation.scale <= 0.0f)
			return false;
		const SElement& authored = instance->definition.elements[index];
		const bool canRotate = authored.type == EElementType::Panel
			|| (authored.type == EElementType::Image && authored.slice == Vec4(ZERO));
		if (presentation.rotationDegrees != 0 && (!canRotate || authored.subtreeEnd != index + 1))
			return false;
		SElementPresentation& visual = instance->states[index].presentation;
		const float opacity = clamp_tpl(presentation.opacity, 0.0f, 1.0f);
		if (visual.offset != presentation.offset || visual.size != presentation.size || visual.opacity != opacity
		    || visual.rotationDegrees != presentation.rotationDegrees || visual.scale != presentation.scale)
		{
			visual = presentation;
			visual.opacity = opacity;
			instance->InvalidatePaint();
		}
		return true;
	}

	bool SetImageSource(CanvasId canvas, const char* element, const char* path) override
	{
		SCanvas* instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || instance->definition.elements[index].type != EElementType::Image)
			return false;
		string& current = instance->states[index].imageSource;
		const char* source = path ? path : "";
		if (current == source)
			return true;
		if (*source && (!gEnv->pCryPak || !gEnv->pCryPak->IsFileExist(source)))
			return false;
		current = source;
		instance->InvalidatePaint();
		return true;
	}

	bool AttachCanvasSurface(IEntity& entity, const char* asset, const char* materialTemplate) override
	{
		return SetEntityCanvasSurface(entity, asset, materialTemplate);
	}

	SCanvasStats GetCanvasStats(CanvasId canvas) const override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return {};
		const SCanvas& instance = found->second;
		SCanvasStats stats = instance.stats;
		stats.cpuSamples = std::min(instance.cpuFrames, static_cast<uint32>(instance.cpuTimings.size()));
		if (stats.cpuSamples)
		{
			auto readings = instance.cpuTimings;
			const auto p95 = readings.begin() + (stats.cpuSamples * 95 + 99) / 100 - 1;
			std::nth_element(readings.begin(), p95, readings.begin() + stats.cpuSamples);
			stats.cpuP95Milliseconds = *p95;
		}
		return stats;
	}

	bool SetBinding(CanvasId canvas, const char* name, const SBindingValue& value) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->SetBinding(name, value);
	}

	bool GetBinding(CanvasId canvas, const char* name, SBindingValue& value) const override
	{
		const auto found = m_canvases.find(canvas);
		return found != m_canvases.end() && found->second.GetBinding(name, value);
	}

	bool VisitBinding(CanvasId canvas, const char* name, TResultVisitor<SBindingValue> visitor, void* context) const override
	{
		SBindingValue value;
		if (!visitor || !GetBinding(canvas, name, value))
			return false;
		visitor(value, context);
		return true;
	}

	bool RegisterBinding(const SBindingDescriptor& field) override
	{
		if (!field.name || !*field.name || std::strlen(field.name) > 96 || field.type > EBindingType::Toggle)
			return false;
		const auto found = m_bindingDescriptors.find(field.name);
		if (found != m_bindingDescriptors.end())
			return found->second.first == field.type;
		if (m_bindingDescriptors.size() >= 1024)
			return false;
		m_bindingDescriptors.emplace(field.name, std::make_pair(field.type, string(field.description ? field.description : "")));
		return true;
	}

	void VisitBindings(TBindingDescriptorVisitor visitor, void* context) const override
	{
		if (visitor)
			for (const auto& field : m_bindingDescriptors)
				visitor({ field.first.c_str(), field.second.first, field.second.second.c_str() }, context);
	}

	bool RegisterProjectControl(const SProjectControlDescriptor& control) override
	{
		if (!control.name || !*control.name || std::strlen(control.name) > 80 || !control.widgetAsset || !*control.widgetAsset
		    || !PathUtil::IsRelativePath(control.widgetAsset) || std::strlen(control.widgetAsset) > 240)
			return false;
		const string path = PathUtil::ToUnixPath(string(control.widgetAsset));
		if (path.find("../") != string::npos || std::strcmp(PathUtil::GetExt(path.c_str()), "uiwidget") != 0)
			return false;
		const auto existing = m_projectControls.find(control.name);
		if (existing != m_projectControls.end())
			return existing->second == path;
		if (m_projectControls.size() >= 256)
			return false;
		m_projectControls.emplace(control.name, path);
		return true;
	}

	void VisitProjectControls(TProjectControlVisitor visitor, void* context) const override
	{
		if (visitor)
			for (const auto& control : m_projectControls)
				visitor({ control.first.c_str(), control.second.c_str() }, context);
	}

	bool RegisterAction(const char* name, const char* description) override
	{
		if (!name || !*name || std::strlen(name) > 96)
			return false;
		if (m_actionDescriptors.find(name) != m_actionDescriptors.end())
			return true;
		if (m_actionDescriptors.size() >= 1024)
			return false;
		m_actionDescriptors.emplace(name, description ? description : "");
		return true;
	}

	void VisitActions(TActionDescriptorVisitor visitor, void* context) const override
	{
		if (visitor)
			for (const auto& action : m_actionDescriptors)
				visitor(action.first.c_str(), action.second.c_str(), context);
	}

	bool SetGroupPreview(CanvasId canvas, const char* group, bool visible) override
	{
		SCanvas* instance = Find(canvas);
		if (!instance || !group || !*group)
			return false;
		if (visible)
			for (const SElement& element : instance->definition.elements)
				if (element.group == group)
					for (int parent = element.parent; parent >= 0; parent = instance->definition.elements[parent].parent)
					{
						const string& ancestor = instance->definition.elements[parent].group;
						if (!ancestor.empty())
							instance->SetGroupVisible(ancestor.c_str(), true);
					}
		instance->SetGroupVisible(group, visible);
		instance->SetInputGroup(visible ? group : "");
		return true;
	}

	bool PlayAnimation(CanvasId canvas, const char* element, bool reverse) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->PlayAnimation(element, reverse);
	}

	bool SampleAnimationTrack(CanvasId canvas, const char* element, const char* clip, const char* input,
	                          ETrackProperty property, float time, Vec4& value) const override
	{
		const auto found = m_canvases.find(canvas);
		return found != m_canvases.end() && found->second.SampleAnimationTrack(element, clip, input, property, time, value);
	}

	bool SeekAnimation(CanvasId canvas, const char* element, float seconds) override
	{
		SCanvas* instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || !std::isfinite(seconds) || instance->definition.elements[index].tracks.empty())
			return false;
		auto& state = instance->states[index];
		state.activeAnimation.clear();
		state.animationDirection = 0;
		state.animationTime = clamp_tpl(seconds, 0.0f, instance->definition.elements[index].animationDuration);
		return true;
	}

	bool PlayNamedAnimation(CanvasId canvas, const char* name, bool reverse) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->PlayNamedAnimation(name, reverse);
	}

	bool PreviewNamedAnimation(CanvasId canvas, const char* name) override
	{
		SCanvas* instance = Find(canvas);
		return instance && instance->PreviewNamedAnimation(name);
	}

	bool SetCanvasPlayback(CanvasId canvas, ECanvasPlaybackState state, float time) override
	{
		SCanvas* instance = Find(canvas);
		if (!instance || !std::isfinite(time))
			return false;
		instance->SetPlayback(state, time);
		return true;
	}

	bool GetCanvasPlayback(CanvasId canvas, SCanvasPlaybackInfo& info) const override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return false;
		info = found->second.Playback();
		return true;
	}

	bool SetCanvasLocale(CanvasId canvas, const char* locale) override
	{
		SCanvas* instance = Find(canvas);
		if (!instance || !locale || std::strlen(locale) > 24)
			return false;
		instance->locale = locale;
		return true;
	}

	bool GetElementGeometry(CanvasId canvas, const char* id, SElementGeometry& geometry) const override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return false;
		const SCanvas& instance = found->second;
		const int index = instance.FindElement(id);
		if (index < 0 || !instance.IsVisible(index) || instance.scale <= 0)
			return false;
		const auto& state = instance.states[index];
		const SRect shown = state.geometryTransform.Bounds(state.visualBounds);
		geometry.position = instance.origin + shown.position * instance.scale;
		geometry.size = shown.size * instance.scale;
		geometry.clipPosition = instance.origin + state.visualClip.position * instance.scale;
		geometry.clipSize = state.visualClip.size * instance.scale;
		geometry.focused = instance.focus == index;
		geometry.hovered = instance.hover == index;
		return true;
	}

	bool MeasureCanvas(CanvasId canvas, const Vec2& clientSize) override
	{
		SCanvas* instance = Find(canvas);
		if (!instance || !clientSize.IsValid() || clientSize.x <= 0.0f || clientSize.y <= 0.0f)
			return false;
		instance->SetClientSize(clientSize);
		instance->UpdateLayout();
		instance->UpdateVisuals(0.0f);
		return true;
	}

	float GetElementLayoutScale(CanvasId canvas, const char* id) const override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return 0.0f;
		const SCanvas& instance = found->second;
		const int index = instance.FindElement(id);
		if (index < 0)
			return 0.0f;
		const int parent = instance.definition.elements[index].parent;
		const float parentScale = parent >= 0 ? instance.states[parent].transformScale : 1.0f;
		return instance.scale * instance.states[index].layoutScale * parentScale;
	}

	bool GetTextInputRect(CanvasId canvas, Vec2& position, Vec2& size) const override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end() || found->second.scale <= 0.0f)
			return false;
		const SCanvas& instance = found->second;
		if (instance.IsSearchingDropdown())
		{
			const SRect filter = instance.GetChoicePopup().firstRow;
			position = instance.origin + filter.position * instance.scale;
			size = filter.size * instance.scale;
			return true;
		}
		if (!instance.HasTextFocus())
			return false;
		const SElementState& text = instance.states[instance.focus];
		if (instance.definition.elements[instance.focus].multiline && text.inputCaret.size.y > 0)
		{
			const SRect layoutCaret{ text.visualBounds.position + text.inputCaret.position * text.transformScale,
				text.inputCaret.size * text.transformScale };
			const SRect caret = text.geometryTransform.Bounds(layoutCaret);
			position = instance.origin + caret.position * instance.scale;
			size = caret.size * instance.scale;
			return true;
		}
		const auto caret = std::find_if(text.caretPositions.begin(), text.caretPositions.end(),
			[&text](const auto& point) { return point.first == text.caret; });
		const float offset = caret != text.caretPositions.end() ? caret->second : 8.0f;
		const SRect layoutCaret{ text.visualBounds.position + Vec2(offset * text.transformScale, 0),
			Vec2(1.0f / instance.scale, text.visualBounds.size.y) };
		const SRect region = text.geometryTransform.Bounds(layoutCaret);
		position = instance.origin + region.position * instance.scale;
		size = region.size * instance.scale;
		return true;
	}

	bool GetElementAnchorGeometry(CanvasId canvas, const char* id, SElementAnchorGeometry& geometry) const override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return false;
		const SCanvas& instance = found->second;
		return instance.GetAnchorGeometry(instance.FindElement(id), geometry);
	}

	void SetLayoutOverlay(CanvasId canvas, bool enabled, const char* selectedElement) override
	{
		if (SCanvas* instance = Find(canvas))
		{
			instance->layoutOverlay = enabled;
			instance->inspected = instance->FindElement(selectedElement);
		}
	}

	bool GetCanvasTransform(CanvasId canvas, Vec2& origin, float& scale) const override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end() || found->second.scale <= 0.0f)
			return false;
		origin = found->second.origin;
		scale = found->second.scale;
		return true;
	}

	void SetAuthoringGuides(CanvasId canvas, const SCanvasGuides& guides) override
	{
		if (SCanvas* instance = Find(canvas); instance && guides.position.IsValid())
			instance->guides = guides;
	}

	void VisitCanvasInstances(TCanvasInstanceVisitor visitor, void* context) const override
	{
		if (visitor)
			for (const auto& entry : m_canvases)
				visitor(entry.first, entry.second.definition.sourcePath.c_str(), context);
	}

	bool VisitCanvasDebugSnapshot(CanvasId canvas, TResultVisitor<SCanvasDebugSnapshot> visitor, void* context) const override
	{
		SCanvasDebugSnapshot snapshot;
		if (!visitor || !BuildDebugSnapshot(canvas, snapshot))
			return false;
		visitor(snapshot, context);
		return true;
	}

	bool BuildDebugSnapshot(CanvasId canvas, SCanvasDebugSnapshot& snapshot) const
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return false;
		const SCanvas& instance = found->second;
		snapshot.recording = instance.trace && instance.trace->enabled;
		snapshot.pointerCaptured = std::any_of(m_viewports.begin(), m_viewports.end(),
			[canvas](const auto& entry) { return entry.second.capture == canvas; });
		snapshot.nodes.resize(instance.states.size());
		for (int index = 0; index < static_cast<int>(instance.states.size()); ++index)
		{
			const auto& element = instance.definition.elements[index];
			auto& node = snapshot.nodes[index];
			node.id = element.id;
			node.parent = element.parent;
			DescribeNode(instance, index, node.inspection);
			node.hasBindingValue = instance.GetBinding(element.binding.c_str(), node.bindingValue);
		}
		snapshot.events.clear();
		if (instance.trace)
			snapshot.events.assign(instance.trace->events.begin(), instance.trace->events.end());
		return true;
	}

	bool SetCanvasTraceEnabled(CanvasId canvas, bool enabled) override
	{
		SCanvas* instance = Find(canvas);
		if (!instance)
			return false;
		if (!instance->trace && enabled)
			instance->trace = std::make_unique<SCanvas::STraceLog>();
		if (instance->trace)
			instance->trace->enabled = enabled;
		return true;
	}

	const char* GetElementAtPoint(CanvasId canvas, const Vec2& pointer) override
	{
		SCanvas* instance = Find(canvas);
		const int index = instance ? instance->InspectElement(pointer) : -1;
		return index >= 0 ? instance->definition.elements[index].id.c_str() : "";
	}

	bool VisitInteraction(CanvasId canvas, const Vec2& point,
	                      TResultVisitor<SInteractionInspection> visitor, void* context) override
	{
		SCanvas* instance = Find(canvas);
		if (!visitor || !instance || !point.IsValid() || point.x < 0 || point.y < 0 || point.x > 1 || point.y > 1)
			return false;
		const auto& nodes = instance->definition.elements;
		const auto path = [&nodes](int index)
		{
			string result;
			for (; index >= 0; index = nodes[index].parent)
			{
				const string& id = nodes[index].id;
				if (!id.empty())
					result = result.empty() ? id : id + " / " + result;
			}
			return result;
		};
		visitor({ path(instance->InspectElement(point)), path(instance->InspectHitTarget(point)),
			path(instance->previousFocus), path(instance->focus) }, context);
		return true;
	}

	SBatchBreakdown GetBatchBreakdown(CanvasId canvas) const override
	{
		const auto found = m_canvases.find(canvas);
		return found == m_canvases.end() ? SBatchBreakdown{} : found->second.batchBreakdown;
	}

	void SetLauncherCanvas(CanvasId canvas, bool interactive) override
	{
		if (canvas && !Find(canvas))
			return;
		HandlePointer(LauncherCanvas(), EPointerEvent::Cancel, Vec2(ZERO));
		m_gameplayCanvas = canvas;
		m_gameplayInteractive = interactive;
		UpdateMouseListener();
	}

	bool SetViewportLayer(uint64 viewport, CanvasId canvas, int order, bool interactive, bool modal) override
	{
		SCanvas* const instance = Find(canvas);
		if (!instance)
			return false;
		for (const auto& route : m_viewports)
			if (route.first != viewport && std::any_of(route.second.layers.begin(), route.second.layers.end(),
				[canvas](const SLayer& layer) { return layer.canvas == canvas; }))
				return false;
		SViewport& route = m_viewports[viewport];
		const auto found = std::find_if(route.layers.begin(), route.layers.end(),
			[canvas](const SLayer& layer) { return layer.canvas == canvas; });
		const SLayer layer{ canvas, order, interactive, modal };
		if (found == route.layers.end())
		{
			instance->ResetInitialFocus(Find(KeyboardLayer(viewport)));
			route.layers.push_back(layer);
		}
		else
			*found = layer;
		std::stable_sort(route.layers.begin(), route.layers.end(),
			[](const SLayer& a, const SLayer& b) { return a.order < b.order; });
		if (route.capture && (modal || route.capture == canvas))
			RouteViewportPointer(viewport, EPointerEvent::Cancel, Vec2(ZERO));
		UpdateMouseListener();
		return true;
	}

	void RemoveViewportLayer(uint64 viewport, CanvasId canvas) override
	{
		auto found = m_viewports.find(viewport);
		if (found == m_viewports.end())
			return;
		const SPageTransition& transition = found->second.transition;
		if (transition.incoming && (canvas == transition.outgoing || canvas == transition.incoming))
		{
			const bool outgoing = canvas == transition.outgoing;
			FinishViewportTransition(viewport, found->second);
			if (outgoing)
				return;
			found = m_viewports.find(viewport);
			if (found == m_viewports.end())
				return;
		}
		SViewport& route = found->second;
		const auto layer = std::find_if(route.layers.begin(), route.layers.end(),
			[canvas](const SLayer& entry) { return entry.canvas == canvas; });
		if (layer == route.layers.end())
			return;
		if (route.capture == canvas || route.hover == canvas || route.focus == canvas)
			HandlePointer(canvas, EPointerEvent::Cancel, Vec2(ZERO));
		if (route.capture == canvas) route.capture = 0;
		if (route.hover == canvas) route.hover = 0;
		if (route.focus == canvas) route.focus = 0;
		route.layers.erase(layer);
		if (route.layers.empty())
			m_viewports.erase(found);
		UpdateMouseListener();
	}

	bool RenderViewport(const Vec2& clientSize, const SUIDisplayContext& output) override
	{
		return RenderViewportRoute(RoutedViewport(output.id), clientSize, output);
	}

	bool RenderViewportRoute(uint64 viewport, const Vec2& clientSize, const SUIDisplayContext& output) override
	{
		return RenderScreen(viewport, clientSize, output, 0);
	}

	bool TransitionViewportPages(uint64 viewport, CanvasId outgoing, CanvasId incoming, bool reverse) override
	{
		const auto found = m_viewports.find(viewport);
		SCanvas* previousPage = Find(outgoing);
		SCanvas* nextPage = Find(incoming);
		if (found == m_viewports.end() || !previousPage || outgoing == incoming || !nextPage || !gEnv->pTimer
		    || nextPage->definition.transitionDuration <= 0.0f || (m_reduceMotion && m_reduceMotion->GetIVal()))
			return false;
		SViewport& route = found->second;
		if (route.transition.incoming)
			FinishViewportTransition(viewport, route, incoming);
		const auto oldLayer = std::find_if(route.layers.begin(), route.layers.end(), [outgoing](const SLayer& layer) { return layer.canvas == outgoing; });
		const auto newLayer = std::find_if(route.layers.begin(), route.layers.end(), [incoming](const SLayer& layer) { return layer.canvas == incoming; });
		if (oldLayer == route.layers.end() || newLayer == route.layers.end())
			return false;
		RouteViewportPointer(viewport, EPointerEvent::Cancel, Vec2(ZERO));
		oldLayer->interactive = oldLayer->modal = false;
		if (!previousPage->definition.transitionOutAnimation.empty())
			previousPage->PlayNamedAnimation(previousPage->definition.transitionOutAnimation.c_str(), reverse);
		if (!nextPage->definition.transitionInAnimation.empty())
			nextPage->PlayNamedAnimation(nextPage->definition.transitionInAnimation.c_str(), reverse);
		const bool animateScrim = previousPage->definition.pageScrim.width > 0.0f || nextPage->definition.pageScrim.width > 0.0f;
		route.transition = { outgoing, incoming, gEnv->pTimer->GetAsyncTime(),
			nextPage->definition.transitionDuration, nextPage->definition.transitionOffset * (reverse ? -1.0f : 1.0f),
			animateScrim ? std::min(oldLayer, newLayer)->canvas : 0 };
		UpdateViewportTransition(viewport, route);
		return true;
	}

	bool IsViewportTransitionActive(uint64 viewport) const override
	{
		const auto found = m_viewports.find(viewport);
		return found != m_viewports.end() && found->second.transition.incoming != 0;
	}

	bool RouteViewportPointer(uint64 viewport, EPointerEvent event, const Vec2& position) override
	{
		return RouteViewportPointerWithModifiers(viewport, event, position, gEnv->pInput && (gEnv->pInput->GetModifiers() & eMM_Shift));
	}

	bool RouteViewportPointerWithModifiers(uint64 viewport, EPointerEvent event, const Vec2& position, bool extendSelection) override
	{
		const auto found = m_viewports.find(RoutedViewport(viewport));
		if (found == m_viewports.end())
			return false;
		SViewport& route = found->second;
		if (event == EPointerEvent::Leave || event == EPointerEvent::Cancel)
		{
			const CanvasId current = route.capture ? route.capture : route.hover;
			if (current)
				HandlePointer(current, event, position);
			if (event == EPointerEvent::Cancel)
			{
				if (route.focus && route.focus != current)
					HandlePointer(route.focus, event, position);
				route.capture = route.focus = 0;
			}
			route.hover = 0;
			return current != 0;
		}
		if (route.transition.incoming)
			return true;
		if (route.capture)
		{
			HandleCanvasPointer(route.capture, event, position, extendSelection);
			if (event == EPointerEvent::Release)
				route.capture = 0;
			return true;
		}
		CanvasId target = 0;
		bool blocked = false;
		for (auto layer = route.layers.rbegin(); layer != route.layers.rend(); ++layer)
		{
			if (layer->interactive && HandleCanvasPointer(layer->canvas, event, position, extendSelection))
			{
				target = layer->canvas;
				break;
			}
			if (layer->modal)
			{
				if (event == EPointerEvent::Press)
					if (SCanvas* instance = Find(layer->canvas))
						instance->Trace("Modal blocked pointer", -1, "", position);
				blocked = true;
				break;
			}
		}
		if (route.hover && route.hover != target)
			HandlePointer(route.hover, EPointerEvent::Leave, position);
		route.hover = target;
		if (event == EPointerEvent::Press)
		{
			if (route.focus && route.focus != target)
				HandlePointer(route.focus, EPointerEvent::Cancel, position);
			route.capture = route.focus = target;
		}
		return target != 0 || blocked;
	}

	bool RouteViewportInput(uint64 viewport, const SInputEvent& event) override
	{
		if (event.keyId == eKI_SYS_ConnectDevice || event.keyId == eKI_SYS_DisconnectDevice
		    || (event.deviceType != eIDT_Keyboard && event.deviceType != eIDT_Mouse && event.deviceType != eIDT_Gamepad))
			return false;
		viewport = RoutedViewport(viewport);
		const auto found = m_viewports.find(viewport);
		if (found == m_viewports.end())
			return false;
		const SViewport& route = found->second;
		if (route.transition.incoming)
			return true;
		const CanvasId target = KeyboardLayer(viewport);
		if (target && HandleInputEvent(target, event))
			return true;
		if (viewport == PrimaryViewport && target && event.state == eIS_Pressed
		    && (event.keyId == eKI_Escape || event.keyId == eKI_XI_B || event.keyId == eKI_XI_Start))
		{
			if (SCanvas* instance = Find(target))
				instance->QueueAction("back");
			return true;
		}
		return std::any_of(route.layers.begin(), route.layers.end(), [](const SLayer& layer) { return layer.modal; });
	}

	bool HandleWorldPointer(EPointerEvent event, const Vec3& origin, const Vec3& direction, float distance) override
	{
		return DispatchCanvasRay(*this, event, origin, direction, distance);
	}

	void RenderWorldPreviews() override
	{
		if (!gEnv->IsEditor() || gEnv->IsEditorGameMode())
			return;
		IRenderer* renderer = gEnv->pRenderer;
		IUIRenderer* output = renderer ? renderer->GetUIRenderer() : nullptr;
		SUIDisplayContext display;
		if (output && output->GetActiveDisplayContext(display))
			RenderCanvasSurfaces(*this, *renderer, *output, display);
	}

	void OnHardwareMouseEvent(int x, int y, EHARDWAREMOUSEEVENT event, int wheelDelta) override
	{
		if (gEnv->pConsole && gEnv->pConsole->IsOpened())
			return;
		const CanvasId canvas = OverlayInteractive() ? LauncherCanvas() : 0;
		const Vec2 extent = LauncherClientSize(m_windowSize);
		if (extent.x <= 0.0f || extent.y <= 0.0f)
			return;
		Vec2 point(static_cast<float>(x), static_cast<float>(y));
		// Wheel events can carry screen coordinates or no coordinates at all.
		if (event == HARDWAREMOUSEEVENT_WHEEL && m_mouse)
			m_mouse->GetHardwareMouseClientPosition(&point.x, &point.y);
		const Vec2 position(point.x / extent.x, point.y / extent.y);

		EPointerEvent pointerEvent;
		switch (event)
		{
		case HARDWAREMOUSEEVENT_MOVE:               pointerEvent = EPointerEvent::Move; break;
		case HARDWAREMOUSEEVENT_LBUTTONDOUBLECLICK:
		case HARDWAREMOUSEEVENT_LBUTTONDOWN:        pointerEvent = EPointerEvent::Press; break;
		case HARDWAREMOUSEEVENT_LBUTTONUP:          pointerEvent = EPointerEvent::Release; break;
		case HARDWAREMOUSEEVENT_RBUTTONUP:          pointerEvent = EPointerEvent::Context; break;
		case HARDWAREMOUSEEVENT_WHEEL:
		{
			const float rows = static_cast<float>(wheelDelta) / 120.0f;
			const auto route = m_viewports.find(RoutedViewport(m_activeViewport));
			if (route != m_viewports.end())
				for (auto layer = route->second.layers.rbegin(); layer != route->second.layers.rend(); ++layer)
					if ((layer->interactive && HandleScroll(layer->canvas, position, rows)) || layer->modal)
						return;
			HandleScroll(canvas, position, rows);
			return;
		}
		default: return;
		}

		if (RouteViewportPointer(m_activeViewport, pointerEvent, position) || HandlePointer(canvas, pointerEvent, position))
			HandleWorldPointer(EPointerEvent::Cancel, Vec3(ZERO), Vec3(ZERO), 0);
		else if (m_worldCursor && m_worldCursor->GetIVal())
		{
			const CCamera& camera = gEnv->pSystem->GetViewCamera();
			const Vec2i viewport(static_cast<int>(extent.x), static_cast<int>(extent.y));
			Vec3 nearPoint;
			Vec3 farPoint;
			if (camera.Unproject(Vec3(static_cast<float>(x), extent.y - y, 0), nearPoint, Vec2i(ZERO), viewport)
			    && camera.Unproject(Vec3(static_cast<float>(x), extent.y - y, 1), farPoint, Vec2i(ZERO), viewport))
			{
				const Vec3 ray = farPoint - nearPoint;
				HandleWorldPointer(pointerEvent, nearPoint, ray, ray.GetLength());
			}
		}
	}

	bool OnInputEvent(const SInputEvent& event) override
	{
		if (gEnv->pConsole && gEnv->pConsole->IsOpened())
			return false;
		return RouteViewportInput(m_activeViewport, event) ||
			HandleInputEvent(OverlayInteractive() ? LauncherCanvas() : GetWorldCanvasFocus(), event);
	}

	bool HandleInputEvent(CanvasId canvas, const SInputEvent& event) override
	{
		const SCanvas* instance = Find(canvas);
		if (!instance || event.keyId == eKI_XI_Start
		    || event.keyId == eKI_SYS_ConnectDevice || event.keyId == eKI_SYS_DisconnectDevice)
			return false;
		const bool modal = instance->HasInputGroup();
		if (event.deviceType == eIDT_Keyboard && instance->IsCapturingKey())
		{
#if CRY_PLATFORM_WINDOWS
			if (m_ime && canvas == TextInputCanvas())
				return true;
#endif
			if (event.state != eIS_Pressed)
				return true;
			switch (event.keyId)
			{
			case eKI_Escape: return HandleKey(canvas, EKey::Cancel);
			case eKI_LCtrl: case eKI_RCtrl: case eKI_LShift: case eKI_RShift:
			case eKI_LAlt: case eKI_RAlt: case eKI_LWin: case eKI_RWin: return true;
			default: break;
			}
			string chord;
			if (event.modifiers & eMM_Ctrl) chord += "Ctrl+";
			if (event.modifiers & eMM_Alt) chord += "Alt+";
			if (event.modifiers & eMM_Shift) chord += "Shift+";
			if (event.modifiers & eMM_Win) chord += "Meta+";
			const char* name = event.keyName;
			if (name && *name)
			{
				chord += name;
				CaptureNamedKey(canvas, chord.c_str());
			}
			return true;
		}
		if (event.deviceType == eIDT_Mouse)
			return modal;
#if CRY_PLATFORM_WINDOWS
		if (m_ime && event.deviceType == eIDT_Keyboard && canvas == TextInputCanvas())
			return modal;
#endif
		if (event.state != eIS_Pressed)
			return modal && (event.deviceType == eIDT_Keyboard || event.deviceType == eIDT_Gamepad);
		const bool extend = (event.modifiers & eMM_Shift) != 0;
		if (event.modifiers & eMM_Ctrl)
		{
			switch (event.keyId)
			{
			case eKI_A: return HandleKey(canvas, EKey::SelectAll);
			case eKI_C: return HandleKey(canvas, EKey::Copy);
			case eKI_X: return HandleKey(canvas, EKey::Cut);
			case eKI_V: return HandleKey(canvas, EKey::Paste);
			case eKI_Z: return HandleKey(canvas, extend ? EKey::Redo : EKey::Undo);
			case eKI_Y: return HandleKey(canvas, EKey::Redo);
			case eKI_Enter: return HandleKey(canvas, EKey::Submit) || HandleKey(canvas, EKey::Activate);
			default: break;
			}
		}
		switch (event.keyId)
		{
		case eKI_Escape:
		case eKI_XI_B:         return HandleKey(canvas, EKey::Cancel);
		case eKI_Tab:          return HandleKey(canvas, extend ? EKey::Previous : EKey::Next);
		case eKI_Space:        return !(event.modifiers & (eMM_Ctrl | eMM_Alt | eMM_Win)) && HandleKey(canvas, EKey::Space);
		case eKI_Left:         return HandleKey(canvas, EKey::Left, extend) || HandleKey(canvas, EKey::Previous);
		case eKI_Right:        return HandleKey(canvas, EKey::Right, extend) || HandleKey(canvas, EKey::Next);
		case eKI_Up:
		case eKI_XI_DPadUp:    return HandleKey(canvas, EKey::Up, extend);
		case eKI_XI_DPadLeft:  return HandleKey(canvas, EKey::Previous);
		case eKI_Down:
		case eKI_XI_DPadDown:  return HandleKey(canvas, EKey::Down, extend);
		case eKI_XI_DPadRight: return HandleKey(canvas, EKey::Next);
		case eKI_Enter:
		case eKI_XI_A:         return HandleKey(canvas, EKey::Activate);
		case eKI_Backspace:    return HandleKey(canvas, EKey::Backspace);
		case eKI_Delete:       return HandleKey(canvas, EKey::Delete);
		case eKI_Home:         return HandleKey(canvas, EKey::Home, extend);
		case eKI_End:          return HandleKey(canvas, EKey::End, extend);
		default:               return modal && (event.deviceType == eIDT_Keyboard || event.deviceType == eIDT_Gamepad);
		}
	}

	int GetPriority() const override { return 100; }

	bool OnInputEventUI(const SUnicodeEvent& event) override
	{
		if (event.inputChar < 32 || event.inputChar == 127
		    || (gEnv->pConsole && gEnv->pConsole->IsOpened()))
			return false;
		const uint32 codepoint = event.inputChar;
		string text;
		Unicode::Convert(text, &codepoint, &codepoint + 1);
		return HandleText(TextInputCanvas(), text.c_str(), false);
	}

#if CRY_PLATFORM_WINDOWS
	bool HandleMessage(CRY_HWND window, UINT message, WPARAM key, LPARAM flags, LRESULT* result) override
	{
		if (message == WM_KILLFOCUS || message == WM_IME_ENDCOMPOSITION)
		{
			if (m_imeCanvas)
				HandleText(m_imeCanvas, "", true);
			m_imeCanvas = 0;
			m_imeCandidates.Clear();
			return false;
		}
		if (gEnv->pConsole && gEnv->pConsole->IsOpened())
			return false;
		if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN)
		{
			const CanvasId canvas = TextInputCanvas();
			const SCanvas* instance = Find(canvas);
			if (!instance)
				return false;
			const bool capturesKey = instance->IsCapturingKey();
			const bool handled = capturesKey ? CaptureWindowsKey(canvas, static_cast<HWND>(window), key, flags)
				: message == WM_KEYDOWN && (!m_imeCanvas || (!instance->HasTextFocus() && !instance->IsSearchingDropdown()))
				  && HandleWindowsKey(canvas, key);
			if (handled)
			{
				*result = 0;
				return true;
			}
			return false;
		}
		if (message != WM_IME_STARTCOMPOSITION && message != WM_IME_COMPOSITION)
			return false;
		const CanvasId canvas = m_imeCanvas ? m_imeCanvas : TextInputCanvas();
		const SCanvas* instance = Find(canvas);
		if (!instance || (!instance->HasTextFocus() && !instance->IsSearchingDropdown()))
			return false;
		m_imeCanvas = canvas;
		const HWND hwnd = static_cast<HWND>(window);
		HIMC context = ImmGetContext(hwnd);
		if (!context)
			return false;
		Vec2 position;
		Vec2 size;
		if (GetTextInputRect(canvas, position, size))
		{
			CANDIDATEFORM candidate{};
			candidate.dwStyle = CFS_CANDIDATEPOS;
			candidate.ptCurrentPos = { static_cast<LONG>(position.x), static_cast<LONG>(position.y + size.y) };
			ImmSetCandidateWindow(context, &candidate);
		}
		if (message == WM_IME_STARTCOMPOSITION)
		{
			HandleText(canvas, "", true);
			ImmReleaseContext(hwnd, context);
			return false;
		}
		bool handled = false;
		bool compositionContinues = false;
		for (const DWORD kind : { GCS_RESULTSTR, GCS_COMPSTR })
		{
			if (!(flags & kind))
				continue;
			const LONG bytes = ImmGetCompositionStringW(context, kind, nullptr, 0);
			if (kind == GCS_COMPSTR && bytes == 0)
				handled |= HandleText(canvas, "", true);
			if (bytes <= 0 || bytes > 2048)
				continue;
			std::wstring wide(static_cast<size_t>(bytes) / sizeof(wchar_t), L'\0');
			if (ImmGetCompositionStringW(context, kind, &wide[0], bytes) == bytes)
			{
				string text;
				Unicode::Convert(text, wide);
				handled |= HandleText(canvas, text.c_str(), kind == GCS_COMPSTR);
				compositionContinues |= kind == GCS_COMPSTR;
			}
		}
		ImmReleaseContext(hwnd, context);
		if (!compositionContinues && (flags & (GCS_RESULTSTR | GCS_COMPSTR)))
		{
			m_imeCanvas = 0;
			m_imeCandidates.Clear();
		}
		if (handled)
			*result = 0;
		return handled;
	}
#endif

private:
	SCanvas* PreparePresentation(CanvasId canvas)
	{
		SCanvas* const instance = Find(canvas);
		if (instance && (!gEnv->IsEditor() || gEnv->IsEditorGameMode()))
		{
			instance->textScale = m_textScale ? clamp_tpl(m_textScale->GetFVal(), 1.0f, 1.35f) : 1.0f;
			instance->highContrast = m_highContrast && m_highContrast->GetIVal() != 0;
			instance->reduceMotion = m_reduceMotion && m_reduceMotion->GetIVal() != 0;
		}
		return instance;
	}

	bool RenderScreen(uint64 viewport, const Vec2& clientSize, const SUIDisplayContext& output, CanvasId underlay,
	                  IUIRenderer* outputOverride = nullptr)
	{
		IRenderer* const renderer = gEnv->pRenderer;
		IUIRenderer* const ui = outputOverride ? outputOverride : (renderer ? renderer->GetUIRenderer() : nullptr);
		if (!ui)
			return false;
		m_screenCanvases.clear();
		if (SCanvas* instance = PreparePresentation(underlay))
			m_screenCanvases.push_back(instance);
		const auto route = m_viewports.find(viewport);
		if (route != m_viewports.end())
		{
			UpdateViewportTransition(viewport, route->second);
			for (const SLayer& layer : route->second.layers)
			{
				if (layer.canvas == underlay)
					continue;
				if (SCanvas* instance = PreparePresentation(layer.canvas))
					m_screenCanvases.push_back(instance);
			}
		}
		SSoftwareMouseCursor cursor;
#if CRY_PLATFORM_WINDOWS
		Vec2 caret, caretSize;
		if (viewport == PrimaryViewport && m_imeCanvas && m_imeCanvas == TextInputCanvas()
		    && GetTextInputRect(m_imeCanvas, caret, caretSize) && (!gEnv->pConsole || !gEnv->pConsole->IsOpened()))
		{
			if (SCanvas* candidates = m_imeCandidates.Update(static_cast<HWND>(renderer->GetHWND()), caret, caretSize, clientSize))
				m_screenCanvases.push_back(candidates);
		}
		else
			m_imeCandidates.Clear();
#endif
		const bool showCursor = viewport == PrimaryViewport && m_mouse && m_mouse->GetSoftwareCursor(cursor);
		return m_renderer.RenderLayers(m_screenCanvases, clientSize, renderer, *ui, output, showCursor ? &cursor : nullptr);
	}

	void DispatchCanvasActions()
	{
		std::vector<CanvasId> listeners;
		for (const auto& canvas : m_canvases)
			if (canvas.second.actionHandler)
				listeners.push_back(canvas.first);
		for (CanvasId canvas : listeners)
		{
			for (unsigned dispatched = 0; dispatched < 64; ++dispatched)
			{
				SCanvas* const instance = Find(canvas);
				if (!instance || !instance->actionHandler)
					break;
				const string action = instance->PopAction();
				if (action.empty())
					break;
				instance->actionHandler(canvas, action.c_str(), instance->actionContext);
			}
		}
	}

#if CRY_PLATFORM_LINUX || CRY_PLATFORM_MAC
	static int SDLCALL ObserveSDLTextEvent(void* data, SDL_Event* event)
	{
		if (event->type == SDL_TEXTEDITING && gEnv && CryGetCurrentThreadId() == gEnv->mMainThreadId)
		{
			auto& runtime = *static_cast<CCryGameUI*>(data);
			if (runtime.m_sdlCanvas && (!gEnv->pConsole || !gEnv->pConsole->IsOpened()))
				runtime.HandleText(runtime.m_sdlCanvas, event->edit.text, true);
		}
		return 1;
	}

	void UpdateTextInput(bool playing)
	{
		const CanvasId next = playing && (!gEnv->pConsole || !gEnv->pConsole->IsOpened()) ? TextInputCanvas() : 0;
		Vec2 position;
		Vec2 size;
		if (next && GetTextInputRect(next, position, size))
		{
			if (m_sdlCanvas && m_sdlCanvas != next)
				HandleText(m_sdlCanvas, "", true);
			if (!m_sdlCanvas)
			{
				SDL_AddEventWatch(ObserveSDLTextEvent, this);
				if (!SDL_IsTextInputActive())
				{
					SDL_StartTextInput();
					m_startedSDLText = true;
				}
			}
			m_sdlCanvas = next;
			SDL_Rect rect{ static_cast<int>(position.x), static_cast<int>(position.y),
				static_cast<int>(size.x), static_cast<int>(size.y) };
			SDL_SetTextInputRect(&rect);
		}
		else if (m_sdlCanvas)
		{
			SDL_DelEventWatch(ObserveSDLTextEvent, this);
			HandleText(m_sdlCanvas, "", true);
			m_sdlCanvas = 0;
			if (m_startedSDLText)
				SDL_StopTextInput();
			m_startedSDLText = false;
		}
	}
#endif

#if CRY_PLATFORM_WINDOWS
	bool CaptureWindowsKey(CanvasId canvas, HWND window, WPARAM key, LPARAM flags)
	{
		if (key == VK_PROCESSKEY)
			key = ImmGetVirtualKey(window);
		const bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
		if (alt && key == VK_F4)
			return false;
		if (flags & (1L << 30))
			return true;
		switch (key)
		{
		case VK_ESCAPE: return HandleKey(canvas, EKey::Cancel);
		case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
		case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
		case VK_MENU: case VK_LMENU: case VK_RMENU: return true;
		case VK_LWIN: case VK_RWIN: return false;
		default: break;
		}
		string name;
		if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9'))
			name += static_cast<char>(key);
		else
		{
			const UINT scan = MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC_EX);
			const LONG mappedFlags = (scan & 0xff) << 16 | (scan & 0xff00 ? 1L << 24 : 0);
			const LONG scanFlags = static_cast<LONG>(flags) & 0x01ff0000;
			wchar_t keyName[64];
			const int length = GetKeyNameTextW(scanFlags ? scanFlags : mappedFlags, keyName, CRY_ARRAY_COUNT(keyName));
			if (length <= 0)
				return false;
			Unicode::Convert(name, keyName, keyName + length);
		}
		string chord;
		if (GetKeyState(VK_CONTROL) & 0x8000) chord += "Ctrl+";
		if (alt) chord += "Alt+";
		if (GetKeyState(VK_SHIFT) & 0x8000) chord += "Shift+";
		if ((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) & 0x8000) chord += "Meta+";
		chord += name;
		return CaptureNamedKey(canvas, chord.c_str());
	}

	bool HandleWindowsKey(CanvasId canvas, WPARAM vk)
	{
		const bool extend = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
		if (GetKeyState(VK_CONTROL) & 0x8000)
		{
			switch (vk)
			{
			case 'A': return HandleKey(canvas, EKey::SelectAll);
			case 'C': return HandleKey(canvas, EKey::Copy);
			case 'X': return HandleKey(canvas, EKey::Cut);
			case 'V': return HandleKey(canvas, EKey::Paste);
			case 'Z': return HandleKey(canvas, extend ? EKey::Redo : EKey::Undo);
			case 'Y': return HandleKey(canvas, EKey::Redo);
			case VK_RETURN: return HandleKey(canvas, EKey::Submit) || HandleKey(canvas, EKey::Activate);
			default: break;
			}
		}
		switch (vk)
		{
		case VK_TAB: return HandleKey(canvas, extend ? EKey::Previous : EKey::Next);
		case VK_SPACE: return !(GetKeyState(VK_CONTROL) & 0x8000) && HandleKey(canvas, EKey::Space);
		case VK_LEFT: return HandleKey(canvas, EKey::Left, extend) || HandleKey(canvas, EKey::Previous);
		case VK_RIGHT: return HandleKey(canvas, EKey::Right, extend) || HandleKey(canvas, EKey::Next);
		case VK_UP: return HandleKey(canvas, EKey::Up, extend);
		case VK_DOWN: return HandleKey(canvas, EKey::Down, extend);
		case VK_HOME: return HandleKey(canvas, EKey::Home, extend);
		case VK_END: return HandleKey(canvas, EKey::End, extend);
		case VK_BACK: return HandleKey(canvas, EKey::Backspace);
		case VK_DELETE: return HandleKey(canvas, EKey::Delete);
		case VK_RETURN: return HandleKey(canvas, EKey::Activate);
		case VK_ESCAPE: return HandleKey(canvas, EKey::Cancel);
		default: return false;
		}
	}
#endif

	struct SLayer
	{
		CanvasId canvas;
		int order;
		bool interactive;
		bool modal;
	};

	struct SPageTransition
	{
		CanvasId outgoing = 0;
		CanvasId incoming = 0;
		CTimeValue start;
		float duration = 0.0f;
		Vec2 offset = Vec2(ZERO);
		CanvasId scrimLayer = 0;
	};

	struct SViewport
	{
		std::vector<SLayer> layers;
		CanvasId hover = 0;
		CanvasId capture = 0;
		CanvasId focus = 0;
		SPageTransition transition;
	};

	void SetPagePresentation(CanvasId canvas, float opacity, const Vec2& offset, const SPageScrim* scrim = nullptr)
	{
		SCanvas* page = Find(canvas);
		if (!page)
			return;
		const SPageScrim& shade = scrim ? *scrim : page->definition.pageScrim;
		if (page->pageOpacity != opacity || page->pageOffset != offset || !(page->pageScrim == shade))
		{
			page->pageOpacity = opacity;
			page->pageOffset = offset;
			page->pageScrim = shade;
			page->InvalidatePaint();
		}
	}

	void FinishViewportTransition(uint64 viewport, SViewport& route, CanvasId keep = 0)
	{
		const SPageTransition transition = route.transition;
		route.transition = {};
		SetPagePresentation(transition.incoming, 1.0f, Vec2(ZERO));
		SetPagePresentation(transition.outgoing, 1.0f, Vec2(ZERO));
		if (transition.outgoing != keep)
			RemoveViewportLayer(viewport, transition.outgoing);
	}

	void UpdateViewportTransition(uint64 viewport, SViewport& route)
	{
		const SPageTransition& transition = route.transition;
		if (!transition.incoming)
			return;
		const float elapsed = gEnv->pTimer ? (gEnv->pTimer->GetAsyncTime() - transition.start).GetSeconds() : transition.duration;
		if (elapsed >= transition.duration || (m_reduceMotion && m_reduceMotion->GetIVal()))
		{
			FinishViewportTransition(viewport, route);
			return;
		}
		const float t = clamp_tpl(elapsed / transition.duration, 0.0f, 1.0f);
		const float blend = t * t * (3.0f - 2.0f * t);
		if (transition.scrimLayer)
		{
			const SPageScrim& from = Find(transition.outgoing)->definition.pageScrim;
			const SPageScrim& to = Find(transition.incoming)->definition.pageScrim;
			const SPageScrim scrim{ from.width + (to.width - from.width) * blend,
				InterpolateColor(from.color, to.color, blend) };
			const SPageScrim hidden;
			// The two pages share one moving scrim between the backdrop and both pages.
			const float enter = std::min(1.0f, t * 3.0f);
			const float leave = std::max(0.0f, 1.0f - t * 3.0f);
			SetPagePresentation(transition.outgoing, leave, -transition.offset * blend,
				transition.scrimLayer == transition.outgoing ? &scrim : &hidden);
			SetPagePresentation(transition.incoming, enter, transition.offset * (1.0f - blend),
				transition.scrimLayer == transition.incoming ? &scrim : &hidden);
			return;
		}
		SetPagePresentation(transition.outgoing, 1.0f - blend, -transition.offset * blend);
		SetPagePresentation(transition.incoming, blend, transition.offset * (1.0f - blend));
	}

	uint64 RoutedViewport(uint64 viewport) const
	{
		return viewport == m_activeViewport && m_viewports.find(viewport) == m_viewports.end() ? PrimaryViewport : viewport;
	}

	CanvasId KeyboardLayer(uint64 viewport) const
	{
		const auto found = m_viewports.find(viewport);
		if (found == m_viewports.end())
			return 0;
		const SViewport& route = found->second;
		if (route.transition.incoming)
			return 0;
		CanvasId first = 0;
		for (auto layer = route.layers.rbegin(); layer != route.layers.rend(); ++layer)
		{
			if (layer->interactive && layer->canvas == route.focus)
				return route.focus;
			if (layer->interactive && !first)
				first = layer->canvas;
			if (layer->modal)
				return layer->interactive ? layer->canvas : 0;
		}
		return first;
	}

	CanvasId TextInputCanvas() const
	{
		const uint64 viewport = RoutedViewport(m_activeViewport);
		if (const CanvasId layer = KeyboardLayer(viewport))
			return layer;
		const auto route = m_viewports.find(viewport);
		if (route != m_viewports.end() && std::any_of(route->second.layers.begin(), route->second.layers.end(),
			[](const SLayer& layer) { return layer.modal; }))
			return 0;
		return OverlayInteractive() ? LauncherCanvas() : GetWorldCanvasFocus();
	}

#if !defined(_RELEASE)
	static void PostGamepadPress(IConsoleCmdArgs* args)
	{
		if (args->GetArgCount() != 2 || !gEnv->pInput)
			return;

		const char* name = args->GetArg(1);
		const std::pair<const char*, EKeyId> buttons[] = {
			{ "start", eKI_XI_Start }, { "up", eKI_XI_DPadUp }, { "down", eKI_XI_DPadDown }, { "a", eKI_XI_A }
		};
		for (const auto& button : buttons)
		{
			if (std::strcmp(name, button.first) != 0)
				continue;
			SInputEvent event;
			event.deviceType = eIDT_Gamepad;
			event.keyId = button.second;
			event.keyName = button.first;
			event.state = eIS_Pressed;
			event.value = 1;
			gEnv->pInput->PostInputEvent(event);
			event.state = eIS_Released;
			event.value = 0;
			gEnv->pInput->PostInputEvent(event);
			return;
		}
	}
#endif

	static CCryGameUI* GetInstance()
	{
		Cry::IPluginManager* manager = gEnv->pSystem->GetIPluginManager();
		return manager ? static_cast<CCryGameUI*>(manager->QueryPlugin<ICryGameUI>()) : nullptr;
	}

	static void DumpCanvasStats(IConsoleCmdArgs*)
	{
		CCryGameUI* ui = GetInstance();
		if (!ui)
			return;
		for (const auto& entry : ui->m_canvases)
		{
			const SCanvasStats stats = ui->GetCanvasStats(entry.first);
			if (!stats.cpuSamples)
				continue;
			CryLogAlways("[CryGameUI] Canvas %" PRIu64 ": %u draw commands, %u quads, %u visible nodes, %u visible rows, %u layout passes (%.3f ms), "
			             "%.3f ms CPU, %.3f ms P95 (%u frames)",
				entry.first, stats.drawCalls, stats.quads, stats.visibleElements, stats.visibleListRows, stats.layoutPasses,
				stats.layoutMilliseconds, stats.submitMilliseconds, stats.cpuP95Milliseconds, stats.cpuSamples);
#if !defined(_RELEASE)
			const auto batch = ui->GetBatchBreakdown(entry.first);
			CryLogAlways("[CryGameUI] Command changes: %u texture, %u clipping, %u blend, %u mask, %u shader",
			             batch.texture, batch.clipping, batch.blending, batch.masking, batch.shader);
#endif
		}
	}

#if !defined(_RELEASE)
	static void SetDebugTrace(IConsoleCmdArgs* args)
	{
		if (CCryGameUI* ui = GetInstance(); ui && args->GetArgCount() == 3)
			ui->SetCanvasTraceEnabled(std::strtoull(args->GetArg(1), nullptr, 10), std::strcmp(args->GetArg(2), "1") == 0);
	}

	static void DumpDebugSnapshot(IConsoleCmdArgs* args)
	{
		CCryGameUI* ui = GetInstance();
		if (!ui)
			return;
		if (args->GetArgCount() == 1)
		{
			ui->VisitCanvasInstances([](CanvasId canvas, const char* source, void*)
			{
				CryLogAlways("[CryGameUI] %" PRIu64 "  %s", canvas, *source ? source : "Preview");
			}, nullptr);
			return;
		}
		SCanvasDebugSnapshot snapshot;
		if (!ui->BuildDebugSnapshot(std::strtoull(args->GetArg(1), nullptr, 10), snapshot))
			return;
		for (const SCanvasDebugNode& node : snapshot.nodes)
		{
			const SNodeInspection& info = node.inspection;
			CryLogAlways("[CryGameUI] parent=%d %s rect=(%.1f,%.1f %.1fx%.1f) clip=(%.1f,%.1f %.1fx%.1f) vis=%u hit=%d focus=%d",
				node.parent, node.id.c_str(), info.position.x, info.position.y, info.size.x, info.size.y,
				info.clipPosition.x, info.clipPosition.y, info.clipSize.x, info.clipSize.y,
				unsigned(info.visibility.effective), int(info.visibility.hitTestable), int(info.focused));
		}
		for (const SCanvasTraceEvent& event : snapshot.events)
			CryLogAlways("[CryGameUI] %.3f %s %s %s", event.time, event.event.c_str(), event.target.c_str(), event.detail.c_str());
	}

	static void DumpNodeInspection(IConsoleCmdArgs* args)
	{
		CCryGameUI* ui = GetInstance();
		if (ui && args->GetArgCount() == 3)
		{
			char* x = nullptr;
			char* y = nullptr;
			const Vec2 point(std::strtof(args->GetArg(1), &x), std::strtof(args->GetArg(2), &y));
			if (!x || !y || *x || *y)
				return;
			for (const auto& entry : ui->m_canvases)
			{
				SInteractionInspection info;
				if (ui->InspectInteraction(entry.first, point, info))
					CryLogAlways("[CryGameUI] Canvas %" PRIu64 " visual=%s hit=%s focus=%s -> %s", entry.first,
					             info.visualPath.c_str(), info.hitPath.c_str(), info.previousFocus.c_str(), info.focus.c_str());
			}
			return;
		}
		if (!ui || args->GetArgCount() != 2)
			return;
		const char* id = args->GetArg(1);
		for (const auto& canvas : ui->m_canvases)
		{
			SNodeInspection info;
			if (!ui->InspectNode(canvas.first, id, info))
				continue;
			const char* reasons[] = { "none", "node", "parent", "group", "condition", "preview", "popup" };
			CryLogAlways("[CryGameUI] %s canvas=%" PRIu64 " asset=%s style=%s binding=%s action=%s",
				id, canvas.first, info.asset.c_str(), info.style.c_str(), info.binding.c_str(), info.action.c_str());
			CryLogAlways("[CryGameUI] position %.1f,%.1f size %.1f,%.1f clip %.1f,%.1f %.1f,%.1f visibility=%s hit=%d focus=%d hover=%d pressed=%d",
				info.position.x, info.position.y, info.size.x, info.size.y, info.clipPosition.x, info.clipPosition.y,
				info.clipSize.x, info.clipSize.y, reasons[static_cast<size_t>(info.visibility.cause)],
				info.visibility.hitTestable, info.focused, info.hovered, info.pressed);
		}
	}

	static void FillList(IConsoleCmdArgs* args)
	{
		if (args->GetArgCount() != 3)
			return;
		char* end = nullptr;
		const long count = std::strtol(args->GetArg(2), &end, 10);
		CCryGameUI* ui = GetInstance();
		if (!ui || !end || *end || count <= 0 || count > 100000)
			return;
		std::vector<string> rows;
		rows.reserve(count);
		for (long i = 1; i <= count; ++i)
		{
			stack_string text;
			text.Format("Row %ld", i);
			rows.emplace_back(text.c_str());
		}
		std::vector<const char*> values;
		values.reserve(rows.size());
		for (const string& row : rows)
			values.push_back(row.c_str());
		if (ui->SetItems(ui->LauncherCanvas(), args->GetArg(1), values.data(), values.size()))
			CryLogAlways("[CryGameUI] Bound %ld rows to %s", count, args->GetArg(1));
	}
#endif

	static bool Compile(const XmlNodeRef& document, const char* path, SCanvasDefinition& definition, SAssetDiagnostic& diagnostic)
	{
		return CompileCanvasDefinition(document, path,
			[](const char* file) { return gEnv->pSystem->LoadXmlFromFile(file); },
			[](const char* file) { return gEnv->pCryPak && gEnv->pCryPak->IsFileExist(file); },
			definition, diagnostic, ResolveProjectAsset);
	}

	CanvasId InsertCanvas(std::shared_ptr<const SCanvasDefinition> definition)
	{
		const CanvasId id = ++m_nextId;
		m_canvases.try_emplace(id, std::move(definition));
		return id;
	}

	SCanvas* Find(CanvasId id)
	{
		const auto found = m_canvases.find(id);
		return found == m_canvases.end() ? nullptr : &found->second;
	}

	CanvasId LauncherCanvas() const { return m_gameplayCanvas ? m_gameplayCanvas : m_launcherCanvas; }
	bool OverlayInteractive() const { return m_gameplayCanvas ? m_gameplayInteractive : m_launcherCanvas != 0; }

	void UpdateMouseListener()
	{
		const bool playing = !m_stopping && (!gEnv->IsEditor() || gEnv->IsEditorGameMode());
		const auto viewport = m_viewports.find(RoutedViewport(m_activeViewport));
		const bool layered = viewport != m_viewports.end() && std::any_of(viewport->second.layers.begin(),
			viewport->second.layers.end(), [](const SLayer& layer) { return layer.interactive || layer.modal; });
		const bool showMouse = playing && (OverlayInteractive() || layered || (m_worldCursor && m_worldCursor->GetIVal()));
		if (showMouse && !m_mouse && gEnv->pHardwareMouse)
		{
			m_mouse = gEnv->pHardwareMouse;
			m_mouse->AddListener(this);
			m_mouse->IncrementCounter();
		}
		else if (!showMouse && m_mouse)
		{
			if (gEnv && gEnv->pHardwareMouse == m_mouse)
			{
				m_mouse->RemoveListener(this);
				m_mouse->DecrementCounter();
			}
			m_mouse = nullptr;
		}
		if (showMouse && !m_input && gEnv->pInput)
		{
			m_input = gEnv->pInput;
			m_input->AddEventListener(this);
#if CRY_PLATFORM_WINDOWS
			if (IImeManager* ime = gEnv->pSystem->GetImeManager())
				m_ime = ime->SetMessageHandler(this);
#endif
		}
		else if (!showMouse && m_input)
		{
			if (gEnv->pInput == m_input)
				m_input->RemoveEventListener(this);
			m_input = nullptr;
#if CRY_PLATFORM_WINDOWS
			if (m_ime)
			{
				if (IImeManager* ime = gEnv->pSystem->GetImeManager())
					ime->SetMessageHandler(nullptr);
				m_ime = false;
			}
#endif
		}
	}

	void Stop()
	{
		m_stopping = true;
		m_launcherCanvas = 0;
		m_gameplayCanvas = 0;
		if (gEnv)
		{
#if CRY_PLATFORM_LINUX || CRY_PLATFORM_MAC
			UpdateTextInput(false);
#endif
			UpdateMouseListener();
			ReleaseCanvasSurfaces(*this);
		}
		m_canvases.clear();
		m_viewports.clear();
		m_renderer.ReleaseResources();
	}

	std::unordered_map<CanvasId, SCanvas> m_canvases;
	std::map<string, std::pair<EBindingType, string>> m_bindingDescriptors;
	std::map<string, string> m_projectControls;
	std::map<string, string> m_actionDescriptors;
	std::unordered_map<std::string, std::weak_ptr<const SCanvasDefinition>> m_assets;
	std::map<uint64, SViewport> m_viewports;
	std::vector<SCanvas*> m_screenCanvases;
	uint64                                m_activeViewport = 0;
	CCanvasRenderer                       m_renderer;
	string                                m_requestedPath;
	ICVar*                                m_startupCanvas = nullptr;
	ICVar*                                m_worldCursor = nullptr;
	ICVar*                                m_textScale = nullptr;
	ICVar*                                m_highContrast = nullptr;
	ICVar*                                m_reduceMotion = nullptr;
#if CRY_PLATFORM_LINUX || CRY_PLATFORM_MAC
	CanvasId                              m_sdlCanvas = 0;
	bool                                  m_startedSDLText = false;
#endif
	IHardwareMouse*                       m_mouse = nullptr;
	IInput*                               m_input = nullptr;
	CanvasId                              m_launcherCanvas = 0;
	CanvasId                              m_gameplayCanvas = 0;
	CanvasId                              m_nextId = 0;
	bool                                  m_gameplayInteractive = false;
	bool                                  m_stopping = false;
	bool                                  m_surfaceRegistered = false;
	Vec2                                  m_windowSize = Vec2(ZERO);
#if CRY_PLATFORM_WINDOWS
	bool                                  m_ime = false;
	CanvasId                              m_imeCanvas = 0;
	CWindowsImeCandidates                 m_imeCandidates;
#endif
};

CRYREGISTER_SINGLETON_CLASS(CCryGameUI)
}
