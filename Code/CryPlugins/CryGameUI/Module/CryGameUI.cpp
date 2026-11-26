#include "StdAfx.h"
#include "Canvas.h"
#include "CanvasRenderer.h"
#include "UnicodeGraphemes.h"
#include "WorldCanvas.h"

#if CRY_PLATFORM_WINDOWS
#include <CryCore/Platform/CryWindows.h>
#include <CrySystem/IImeManager.h>
#include <CrySystem/IWindowMessageHandler.h>
#include <imm.h>
#elif CRY_PLATFORM_LINUX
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
#elif CRY_PLATFORM_LINUX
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
#elif CRY_PLATFORM_LINUX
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
#if !defined(_RELEASE)
			gEnv->pConsole->RemoveCommand("ui_gameui_spawn_surface");
			gEnv->pConsole->RemoveCommand("ui_gameui_stats");
			gEnv->pConsole->RemoveCommand("ui_gameui_fill_list");
			gEnv->pConsole->RemoveCommand("ui_gameui_gamepad");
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
#if !defined(_RELEASE)
			REGISTER_COMMAND("ui_gameui_spawn_surface", SpawnCanvasSurface, VF_NULL,
				"Place a world-space Game UI surface in front of the current camera. Usage: ui_gameui_spawn_surface path.uicanvas");
			REGISTER_COMMAND("ui_gameui_stats", DumpCanvasStats, VF_NULL,
				"Report the submitted quads, draw commands, and visible list rows of the current UI canvas.");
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
		IRenderer* const renderer = gEnv->pRenderer;
		IUIRenderer* const ui = renderer ? renderer->GetUIRenderer() : nullptr;
		SUIDisplayContext output;
		if (ui && ui->GetActiveDisplayContext(output))
		{
			m_windowSize = LauncherClientSize(Vec2(static_cast<float>(output.width), static_cast<float>(output.height)));
			m_activeViewport = output.id;
			RenderCanvasSurfaces(*this, *renderer, *ui, output);
			if (playing)
				if (const CanvasId canvas = LauncherCanvas())
					RenderCanvas(canvas, m_windowSize, output);
			RenderViewport(m_windowSize, output);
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

	bool ValidateAsset(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic) const override
	{
		if (document && document->isTag("Styles"))
			return ValidateStyleSheet(document, path, diagnostic);
		SCanvasDefinition definition;
		return Compile(document, path, definition, diagnostic);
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
		const auto found = m_canvases.find(canvas);
		IRenderer* const renderer = gEnv->pRenderer;
		if (found == m_canvases.end() || !renderer)
			return false;

		IUIRenderer* const ui = renderer->GetUIRenderer();
		return ui && m_renderer.Render(found->second, clientSize, *renderer, *ui, output, target);
	}

	bool HandlePointer(CanvasId canvas, EPointerEvent event, const Vec2& position) override
	{
		const auto found = m_canvases.find(canvas);
		if (found == m_canvases.end())
			return false;

		const SElement* activated = nullptr;
		const bool handled = found->second.HandlePointer(event, position, activated);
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
			if (!instance->HasTextFocus())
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
		if (index < 0 || !utf8 || std::strlen(utf8) > 512)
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
		}
		return true;
	}

	bool SetValue(CanvasId canvas, const char* element, float value) override
	{
		SCanvas* const instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || !std::isfinite(value) || BindingType(instance->definition.elements[index].type) != EBindingType::Number)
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
		SCanvas* const instance = Find(canvas);
		const int index = instance ? instance->FindElement(element) : -1;
		if (index < 0 || count > 100000 || (count && !items)
		    || instance->definition.elements[index].type != EElementType::List)
			return false;
		SElementState& state = instance->states[index];
		const float rowHeight = instance->definition.elements[index].rowHeight;
		const size_t oldFirst = static_cast<size_t>(state.scroll / rowHeight);
		const uint64 topKey = oldFirst < state.items.size() ? state.items[oldFirst].first : 0;
		std::vector<std::pair<uint64, string>> values;
		values.reserve(count);
		std::unordered_set<uint64> keys;
		keys.reserve(count);
		float newScroll = state.scroll;
		for (size_t i = 0; i < count; ++i)
		{
			if (!items[i].text || !items[i].key || std::strlen(items[i].text) > MaxTextBytes || !keys.insert(items[i].key).second)
				return false;
			values.emplace_back(items[i].key, items[i].text);
			if (items[i].key == topKey)
				newScroll = i * rowHeight + std::fmod(state.scroll, rowHeight);
		}
		state.items = std::move(values);
		state.scroll = clamp_tpl(newScroll, 0.0f, std::max(0.0f, count * rowHeight - state.bounds.size.y));
		if (keys.count(state.selectedRow) == 0)
			state.selectedRow = 0;
		return true;
	}

	uint64 GetSelectedListKey(CanvasId canvas, const char* element) const override
	{
		const auto found = m_canvases.find(canvas);
		const int index = found == m_canvases.end() ? -1 : found->second.FindElement(element);
		return index >= 0 ? found->second.states[index].selectedRow : 0;
	}

	void SetGroupVisible(CanvasId canvas, const char* group, bool visible) override
	{
		if (SCanvas* instance = Find(canvas))
			instance->SetGroupVisible(group, visible);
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
		geometry.position = instance.origin + state.visualBounds.position * instance.scale;
		geometry.size = state.visualBounds.size * instance.scale;
		geometry.clipPosition = instance.origin + state.visualClip.position * instance.scale;
		geometry.clipSize = state.visualClip.size * instance.scale;
		geometry.focused = instance.focus == index;
		geometry.hovered = instance.hover == index;
		return true;
	}

	void SetLayoutOverlay(CanvasId canvas, bool enabled, const char* selectedElement) override
	{
		if (SCanvas* instance = Find(canvas))
		{
			instance->layoutOverlay = enabled;
			instance->inspected = instance->FindElement(selectedElement);
		}
	}

	string InspectElement(CanvasId canvas, const Vec2& pointer) override
	{
		SCanvas* instance = Find(canvas);
		const int index = instance ? instance->InspectElement(pointer) : -1;
		return index >= 0 ? instance->definition.elements[index].id : string();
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
		if (!Find(canvas))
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
			route.layers.push_back(layer);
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
		const auto found = m_viewports.find(viewport);
		if (found == m_viewports.end())
			return;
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
		const auto route = m_viewports.find(output.id);
		if (route == m_viewports.end())
			return false;
		bool rendered = false;
		for (const SLayer& layer : route->second.layers)
			rendered |= RenderCanvas(layer.canvas, clientSize, output);
		return rendered;
	}

	bool RouteViewportPointer(uint64 viewport, EPointerEvent event, const Vec2& position) override
	{
		const auto found = m_viewports.find(viewport);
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
		if (route.capture)
		{
			HandlePointer(route.capture, event, position);
			if (event == EPointerEvent::Release)
				route.capture = 0;
			return true;
		}
		CanvasId target = 0;
		bool blocked = false;
		for (auto layer = route.layers.rbegin(); layer != route.layers.rend(); ++layer)
		{
			if (layer->interactive && HandlePointer(layer->canvas, event, position))
			{
				target = layer->canvas;
				break;
			}
			if (layer->modal)
			{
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
		const auto found = m_viewports.find(viewport);
		if (found == m_viewports.end())
			return false;
		const SViewport& route = found->second;
		const CanvasId target = KeyboardLayer(viewport);
		if (target && HandleInputEvent(target, event))
			return true;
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
		case HARDWAREMOUSEEVENT_WHEEL:
		{
			const float rows = static_cast<float>(wheelDelta) / 120.0f;
			const auto route = m_viewports.find(m_activeViewport);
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
			default: break;
			}
		}
		switch (event.keyId)
		{
		case eKI_Escape:       return HandleKey(canvas, EKey::Cancel);
		case eKI_Tab:          return HandleKey(canvas, extend ? EKey::Previous : EKey::Next);
		case eKI_Left:         return HandleKey(canvas, EKey::Left, extend) || HandleKey(canvas, EKey::Previous);
		case eKI_Right:        return HandleKey(canvas, EKey::Right, extend) || HandleKey(canvas, EKey::Next);
		case eKI_Up:
		case eKI_XI_DPadUp:
		case eKI_XI_DPadLeft:  return HandleKey(canvas, EKey::Previous);
		case eKI_Down:
		case eKI_XI_DPadDown:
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
			return false;
		}
		if (gEnv->pConsole && gEnv->pConsole->IsOpened())
			return false;
		if (message == WM_KEYDOWN)
		{
			const CanvasId canvas = TextInputCanvas();
			if (canvas && !m_imeCanvas && HandleWindowsKey(canvas, key))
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
		if (!instance || !instance->HasTextFocus())
			return false;
		m_imeCanvas = canvas;
		const HWND hwnd = static_cast<HWND>(window);
		HIMC context = ImmGetContext(hwnd);
		if (!context)
			return false;
		const SElementState& field = instance->states[instance->focus];
		const auto caret = std::find_if(field.caretPositions.begin(), field.caretPositions.end(),
			[&field](const auto& position) { return position.first == field.caret; });
		const Vec2 anchor = field.visualBounds.position + Vec2((caret == field.caretPositions.end() ? 8.0f : caret->second)
			* field.transformScale, field.visualBounds.size.y);
		const Vec2 position = instance->origin + anchor * instance->scale;
		CANDIDATEFORM candidate{};
		candidate.dwStyle = CFS_CANDIDATEPOS;
		candidate.ptCurrentPos = { static_cast<LONG>(position.x), static_cast<LONG>(position.y) };
		ImmSetCandidateWindow(context, &candidate);
		if (message == WM_IME_STARTCOMPOSITION)
		{
			HandleText(canvas, "", true);
			ImmReleaseContext(hwnd, context);
			return false;
		}
		bool handled = false;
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
			}
		}
		ImmReleaseContext(hwnd, context);
		if (handled)
			*result = 0;
		return handled;
	}
#endif

private:
#if CRY_PLATFORM_WINDOWS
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
			default: break;
			}
		}
		switch (vk)
		{
		case VK_TAB: return HandleKey(canvas, extend ? EKey::Previous : EKey::Next);
		case VK_LEFT: return HandleKey(canvas, EKey::Left, extend) || HandleKey(canvas, EKey::Previous);
		case VK_RIGHT: return HandleKey(canvas, EKey::Right, extend) || HandleKey(canvas, EKey::Next);
		case VK_UP: return HandleKey(canvas, EKey::Previous);
		case VK_DOWN: return HandleKey(canvas, EKey::Next);
		case VK_HOME: return HandleKey(canvas, EKey::Home, extend);
		case VK_END: return HandleKey(canvas, EKey::End, extend);
		case VK_BACK: return HandleKey(canvas, EKey::Backspace);
		case VK_DELETE: return HandleKey(canvas, EKey::Delete);
		case VK_RETURN: return HandleKey(canvas, EKey::Activate);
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

	struct SViewport
	{
		std::vector<SLayer> layers;
		CanvasId hover = 0;
		CanvasId capture = 0;
		CanvasId focus = 0;
	};

	CanvasId KeyboardLayer(uint64 viewport) const
	{
		const auto found = m_viewports.find(viewport);
		if (found == m_viewports.end())
			return 0;
		const SViewport& route = found->second;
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
		if (const CanvasId layer = KeyboardLayer(m_activeViewport))
			return layer;
		const auto route = m_viewports.find(m_activeViewport);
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

	static CCryGameUI* GetInstance()
	{
		Cry::IPluginManager* manager = gEnv->pSystem->GetIPluginManager();
		return manager ? static_cast<CCryGameUI*>(manager->QueryPlugin<ICryGameUI>()) : nullptr;
	}

	static void DumpCanvasStats(IConsoleCmdArgs*)
	{
		if (CCryGameUI* ui = GetInstance())
		{
			const SCanvasStats stats = ui->GetCanvasStats(ui->LauncherCanvas());
			CryLogAlways("[CryGameUI] %u draw commands, %u quads, %u visible nodes, %u visible rows, %u layout passes (%.3f ms), "
			             "%.3f ms CPU, %.3f ms P95 (%u frames)",
				stats.drawCalls, stats.quads, stats.visibleElements, stats.visibleListRows, stats.layoutPasses,
				stats.layoutMilliseconds, stats.submitMilliseconds, stats.cpuP95Milliseconds, stats.cpuSamples);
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
		const auto viewport = m_viewports.find(m_activeViewport);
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
			{
				if (m_input->GetExclusiveListener() == this)
					m_input->SetExclusiveListener(nullptr);
				m_input->RemoveEventListener(this);
			}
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
		if (m_input)
		{
			const SCanvas* instance = Find(LauncherCanvas());
			const bool modal = (instance && instance->HasInputGroup()) || (viewport != m_viewports.end() &&
				std::any_of(viewport->second.layers.begin(), viewport->second.layers.end(), [](const SLayer& layer) { return layer.modal; }));
			IInputEventListener* exclusive = m_input->GetExclusiveListener();
			if (modal && !exclusive)
				m_input->SetExclusiveListener(this);
			else if (!modal && exclusive == this)
				m_input->SetExclusiveListener(nullptr);
		}
	}

	void Stop()
	{
		m_stopping = true;
		m_launcherCanvas = 0;
		m_gameplayCanvas = 0;
		if (gEnv)
		{
			UpdateMouseListener();
			ReleaseCanvasSurfaces(*this);
		}
		m_canvases.clear();
		m_viewports.clear();
		m_renderer.ReleaseResources();
	}

	std::unordered_map<CanvasId, SCanvas> m_canvases;
	std::unordered_map<std::string, std::weak_ptr<const SCanvasDefinition>> m_assets;
	std::map<uint64, SViewport> m_viewports;
	uint64                                m_activeViewport = 0;
	CCanvasRenderer                       m_renderer;
	string                                m_requestedPath;
	ICVar*                                m_startupCanvas = nullptr;
	ICVar*                                m_worldCursor = nullptr;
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
#endif
};

CRYREGISTER_SINGLETON_CLASS(CCryGameUI)
}
