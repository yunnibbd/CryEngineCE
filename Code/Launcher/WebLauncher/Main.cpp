#define _LAUNCHER
#define eCryModule eCryM_Launcher

#include <CryCore/Platform/Platform.h>
#include <CryCore/Platform/platform_impl.inl>
#include <CryGame/IGameFramework.h>
#include <CryInput/IHardwareMouse.h>
#include <CryInput/IInput.h>
#include <CryRenderer/IRenderer.h>
#include <CrySystem/IConsole.h>
#include <CrySystem/ISystem.h>
#include <CrySystem/SystemInitParams.h>

#include "WebGPUDevice.h"
#include "WebGPUShaderLibrary.h"

#include <SDL.h>
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <cstdio>
#include <memory>
#include <string>

#ifdef CRY_WEB_UI2D
	#include "WebGPUUI2D.h"
	#include <ICryGameUI.h>
#endif

namespace
{
std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> g_window(nullptr, SDL_DestroyWindow);
WebGPU::CDevice g_device;
WebGPU::CShaderLibrary g_shaders;
#ifdef CRY_WEB_UI2D
WebGPU::CUI2D g_ui(g_device, g_shaders);
#endif
std::unique_ptr<ISystem> g_pSystem;
std::string g_commandLine;
#ifdef CRY_WEB_UI2D
Cry::GameUI::CanvasId g_textCanvas = 0;

Cry::GameUI::ICryGameUI* GetGameUI()
{
	auto* manager = g_pSystem ? g_pSystem->GetIPluginManager() : nullptr;
	return manager ? manager->QueryPlugin<Cry::GameUI::ICryGameUI>() : nullptr;
}
#endif

class CBrowserPrintSink final : public IOutputPrintSink
{
public:
	void Print(const char* message) override { std::puts(message); }
};

CBrowserPrintSink g_printSink;

void SetStatus(const char* state, const char* message)
{
	EM_ASM({
		Module['cryEngineState'] = UTF8ToString($0);
		if (Module['setStatus'])
			Module['setStatus'](UTF8ToString($1));
	}, state, message);
}

bool StartEngine()
{
	SCvarsDefault cvars;
	cvars.sz_r_DriverDef = "WebGPU";
	SSystemInitParams params;
	if (g_commandLine.size() >= sizeof(params.szSystemCmdLine))
		return false;
	cry_strcpy(params.szSystemCmdLine, g_commandLine.c_str());
	params.pCvarsDefault = &cvars;
	params.hWnd = g_window.get();
	params.pPrintSync = &g_printSink;
	params.sLogFileName = "Game.log";
	params.bSkipLiveCreate = true;
	params.bSkipWebsocketServer = true;
	params.bUnattendedMode = true;
	g_pSystem.reset(CreateSystemInterface(params, true));
	if (!g_pSystem)
		return false;
	if (!g_shaders.Load(*g_pSystem))
	{
		std::fputs("Invalid WebGPU shader library.\n", stderr);
		return false;
	}
	return true;
}

#ifdef CRY_WEB_UI2D
void DrawUi()
{
	auto* ui = GetGameUI();
	if (!ui || g_pSystem->GetIRenderer() || !g_ui.Prepare())
		return;
	const auto output = g_device.AcquireFrame();
	bool presented = false;
	double width = 0, height = 0;
	if (output && emscripten_get_element_css_size("#canvas", &width, &height) == EMSCRIPTEN_RESULT_SUCCESS)
	{
		ui->RenderWebScreen(Vec2(float(width), float(height)), { 0, g_device.GetWidth(), g_device.GetHeight() }, g_ui);

		wgpu::RenderPassColorAttachment color;
		color.view = output;
		color.loadOp = wgpu::LoadOp::Clear;
		color.storeOp = wgpu::StoreOp::Store;
		color.clearValue = { 0.02, 0.03, 0.04, 1.0 };
		const auto encoder = g_device.GetDevice().CreateCommandEncoder();
		presented = g_ui.Record(encoder, color);
		if (presented)
			g_device.Submit(encoder.Finish());
	}
	EM_ASM({
		if ($0)
			Module['cryPresentedFrames'] = (Module['cryPresentedFrames'] || 0) + 1;
		Module['cryDeviceGeneration'] = $1;
	}, presented, g_device.GetGeneration());
}
#endif

void SyncBrowserInput()
{
	const bool lockPointer = gEnv->pGameFramework && gEnv->pGameFramework->IsGameStarted() &&
		!gEnv->pGameFramework->IsGamePaused() && (!gEnv->pHardwareMouse || !gEnv->pHardwareMouse->IsCursorVisible());
	Vec2 point(ZERO), extent(ZERO);
	bool textActive = false;
#ifdef CRY_WEB_UI2D
	if (auto* ui = GetGameUI())
	{
		const auto canvas = ui->GetWebTextInputRect(point, extent);
		if (g_textCanvas && canvas != g_textCanvas)
			ui->HandleText(g_textCanvas, "", true);
		g_textCanvas = canvas;
		textActive = canvas != 0;
	}
#endif

	EM_ASM({
		Module['cryUpdateInput'](!!$0, !!$1, $2, $3, $4);
	}, lockPointer, textActive, point.x, point.y, extent.y);
}

void Update()
{
	using EDeviceState = WebGPU::CDevice::EState;
	g_device.Update();
	if (g_device.GetState() == EDeviceState::Failed)
	{
		SetStatus("failed", "Unable to initialize WebGPU.");
		emscripten_cancel_main_loop();
		g_pSystem.reset();
		return;
	}
	if (g_device.GetState() != EDeviceState::Ready)
		return;

	if (!g_pSystem)
	{
		SetStatus("starting", "Starting CRYENGINE…");
		g_device.Clear({ 0.02, 0.03, 0.04, 1.0 });
		if (!StartEngine())
		{
			SetStatus("failed", "CRYENGINE initialization failed. See the browser console.");
			emscripten_cancel_main_loop();
			g_pSystem.reset();
		}
		else
			SetStatus("ready", "");
		return;
	}
	g_shaders.Prepare(g_device);
	if (g_pSystem->DoFrame(SDisplayContextKey(), SGraphicsPipelineKey()))
	{
#ifdef CRY_WEB_UI2D
		DrawUi();
#endif
		SyncBrowserInput();
		return;
	}

	emscripten_cancel_main_loop();
	EM_ASM({ Module['cryUpdateInput'](false, false, 0, 0, 0); });
	g_pSystem.reset();
	SetStatus("stopped", "The game has closed.");
}
}

extern "C" EMSCRIPTEN_KEEPALIVE void CryWebMouseCapture(int capture)
{
	if (g_pSystem && gEnv->pInput)
		gEnv->pInput->GrabInput(capture != 0);
}

extern "C" EMSCRIPTEN_KEEPALIVE void CryWebWindowFocus(int focused)
{
	if (!g_pSystem)
		return;
	if (!focused && gEnv->pInput)
		gEnv->pInput->ClearKeyState();
	g_pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_CHANGE_FOCUS, focused != 0, 0);
}

extern "C" EMSCRIPTEN_KEEPALIVE void CryWebTextInput(const char* text, int composing)
{
#ifdef CRY_WEB_UI2D
	if (auto* ui = GetGameUI())
	{
		Vec2 point, size;
		if (g_textCanvas && g_textCanvas == ui->GetWebTextInputRect(point, size))
			ui->HandleText(g_textCanvas, text, composing != 0);
	}
#endif
}

int main(int argc, char** argv)
{
	// CCmdLine accepts single quotes, double quotes, or brackets around an argument.
	for (int i = 0; i < argc; ++i)
	{
		const std::string argument = argv[i];
		if (i)
			g_commandLine += ' ';
		if (argument.find_first_of(" \t\r\n'\"[]") == std::string::npos)
			g_commandLine += argument;
		else if (argument.find('\'') == std::string::npos)
			g_commandLine += '\'' + argument + '\'';
		else if (argument.find('"') == std::string::npos)
			g_commandLine += '"' + argument + '"';
		else if (argument.find_first_of("[]") == std::string::npos)
			g_commandLine += '[' + argument + ']';
		else
		{
			SetStatus("failed", "Invalid CRYENGINE command line argument.");
			return EXIT_FAILURE;
		}
	}

	if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
	{
		SetStatus("failed", SDL_GetError());
		return EXIT_FAILURE;
	}
	g_window.reset(SDL_CreateWindow("CRYENGINE", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
		1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI));
	if (!g_window)
	{
		SetStatus("failed", SDL_GetError());
		return EXIT_FAILURE;
	}
	SDL_StopTextInput();
	// The browser owns navigation and IDBFS persists the profile. SDL's unload
	// callback returns a string pointer that Emscripten does not convert on Wasm64.
	emscripten_set_beforeunload_callback(nullptr, nullptr);
	g_device.Initialize("#canvas");
	if (g_device.GetState() == WebGPU::CDevice::EState::Failed)
		return EXIT_FAILURE;

	emscripten_set_main_loop(Update, 0, false);
	return EXIT_SUCCESS;
}
