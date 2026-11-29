#pragma once

#include "Canvas/Canvas.h"

#include <CryCore/smartptr.h>
#include <CryRenderer/IUIRenderer.h>
#include <CryString/CryString.h>

#include <memory>
#include <map>
#include <vector>

struct IRenderer;
struct ITexture;
struct SSoftwareMouseCursor;

namespace Cry::GameUI
{
class CFontAtlas;

class CCanvasRenderer
{
public:
	CCanvasRenderer();
	~CCanvasRenderer();

	bool Render(SCanvas& canvas, const Vec2& clientSize, IRenderer* renderer, IUIRenderer& ui,
	            const SUIDisplayContext& output, TUIRenderTargetHandle target = 0);
	bool RenderLayers(const std::vector<SCanvas*>& canvases, const Vec2& clientSize, IRenderer* renderer,
	                  IUIRenderer& ui, const SUIDisplayContext& output, const SSoftwareMouseCursor* cursor);
	void ReleaseResources();

private:
	const SCanvasBatch* PrepareCanvas(SCanvas& canvas, const Vec2& clientSize, IRenderer* renderer,
	                                  IUIRenderer& ui, const SUIDisplayContext& output, CTimeValue start);
	bool ResolveTextures(std::vector<SUIDrawCommand>& commands, size_t first, IRenderer* renderer);
	bool Submit(const SCanvasBatch& batch, const std::vector<SUIDrawCommand>& commands, IUIRenderer& ui,
	            const SUIDisplayContext& output, const Vec2& logicalSize, float dpiScale, TUIRenderTargetHandle target);
	static void RecordCpuTime(SCanvas& canvas, CTimeValue start);
	void BuildBatch(SCanvas& canvas, IRenderer* renderer, const SUIDisplayContext& output,
	                const string& locale, bool drawText, float now);
	void AddQuad(const Vec2& position, const Vec2& size, uint32 color, const Vec2& uvMin,
	             const Vec2& uvMax, EUIShaderVariant shader, const SUIScissorRect& clip, TUITextureHandle texture = 0,
	             bool snapToPixels = false);
	void AddQuad(const SUIVertex (&vertices)[4], EUIShaderVariant shader, const SUIScissorRect& clip,
	             TUITextureHandle texture = 0);
	void AddInputOutline(const Vec2& position, const Vec2& size, float scale, float opacity,
	                     bool highContrast, const SUIScissorRect& clip, uint32 color = 0xff5099d6u);
	void AddFocusIndicator(SCanvas::EFocusIndicator indicator, const SCanvas& canvas, const SElement& element,
	                       const Vec2& position, const Vec2& size, float scale, float opacity, const SUIScissorRect& clip);
	void DrawRoundedMask(const Vec2& position, const Vec2& size, float radius, const SUIScissorRect& clip,
	                     EUIMaskOp operation, uint8 depth);
	struct SImage
	{
		TUITextureHandle handle = 0;
		uint32 width = 0;
		uint32 height = 0;
	};
	SImage ResolveImage(IRenderer* renderer, const string& source);
	void AddImage(IRenderer* renderer, const string& source, const Vec4& slice, const Vec2& position, const Vec2& size,
	              float scale, uint32 color, const SUIScissorRect& clip);
	void AddChoiceArrows(const SCanvas& canvas, const Vec2& position, const Vec2& size, float gutter,
	                     float fontSize, uint32 color, const SUIScissorRect& clip);
	void AddText(const SCanvas& canvas, const Vec2& position, const Vec2& size, const string& text,
	             float fontSize, uint32 color, ETextAlignment alignment, const SUIScissorRect* clipOverride = nullptr,
	             bool wrap = false, float letterSpacing = 0.0f, bool alignTop = false);
	void AddTextField(const SCanvas& canvas, const SElement& element, SElementState& state, const Vec2& position,
	                  const Vec2& size, const SUIScissorRect& clip, uint32 textColor, bool focused, float now);
	void AddMultilineField(const SCanvas& canvas, const SElement& element, SElementState& state,
	                       const Vec2& position, const Vec2& size, const SUIScissorRect& clip, uint32 color, bool focused, float now);
	void AddRichText(const SCanvas& canvas, const SElement& element, const SElementState& state,
	                 const Vec2& position, const Vec2& size, const SUIScissorRect& clip, IRenderer* renderer, float opacity);
	void AddListRow(const SCanvas& canvas, int listIndex, const SElement& list, SElementState& state, size_t index,
	                const Vec2& position, const Vec2& size, const SUIScissorRect& clip, IRenderer* renderer,
	                float opacity);
	void AddListTemplate(const SCanvas& canvas, int listIndex, const SElementState& state, const SListItemState& item, int column,
	                     const Vec2& position, const Vec2& size, const SUIScissorRect& clip, IRenderer* renderer, float opacity);
	void AddTableCells(const SCanvas& canvas, int listIndex, const SElement& table, const SElementState& state,
	                   const SListItemState* item, const Vec2& position, const Vec2& size,
	                   const SUIScissorRect& clip, IRenderer* renderer, float opacity);
	Vec2 ToOutputPixels(const Vec2& position) const;
	SUIScissorRect Clip(const Vec2& position, const Vec2& size) const;

	std::map<string, std::unique_ptr<CFontAtlas>> m_fonts;
	CFontAtlas*                   m_font = nullptr;
	std::map<string, _smart_ptr<ITexture>> m_images;
#if CRY_PLATFORM_WEB
	IUIRenderer*                  m_webOutput = nullptr;
#endif
	uint32                         m_imageGeneration = 0;
	SCanvasBatch                   m_scratch;
	SCanvasBatch                   m_screen;
	std::vector<SUIDrawCommand>    m_submitCommands;
	Vec2                           m_pixelsPerClientUnit = Vec2(1.0f, 1.0f);
	Vec2                           m_pageOffset = Vec2(ZERO);
	Vec2                           m_geometryOrigin = Vec2(ZERO);
	Vec2                           m_geometryScale = Vec2(1, 1);
	Vec2                           m_outputUVScale = Vec2(1, 1);
	const SVisualTransform*        m_geometryTransform = nullptr;
	float                          m_pageOpacity = 1.0f;
	EUIBlendMode                    m_blend = EUIBlendMode::NormalPremultiplied;
	EUIMaskOp                       m_maskOp = EUIMaskOp::None;
	uint8                          m_stencilDepth = 0;
	SUICommandConstants            m_constants;
	bool                           m_startNewCommand = false;
	uint64                         m_nextRetainedLayer = 0;
	uint64                         m_frameId = 0;
};
}
