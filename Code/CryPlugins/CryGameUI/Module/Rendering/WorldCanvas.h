#pragma once

#include "../../Interface/ICryGameUI.h"

struct IConsoleCmdArgs;
struct IRenderer;
struct IUIRenderer;

namespace Cry::GameUI
{
void RegisterCanvasSurface();
void UnregisterCanvasSurface();
void RenderCanvasSurfaces(ICryGameUI& ui, IRenderer& renderer, IUIRenderer& output, const SUIDisplayContext& display);
void ReleaseCanvasSurfaces(ICryGameUI& ui);
bool SetEntityCanvasSurface(IEntity& entity, const char* asset, const char* materialTemplate);
bool DispatchCanvasRay(ICryGameUI& ui, EPointerEvent event, const Vec3& origin, const Vec3& direction, float distance);
CanvasId GetWorldCanvasFocus();
void SpawnCanvasSurface(IConsoleCmdArgs* args);
}
