#pragma once

#include <CryCore/smartptr.h>
#include <CryRenderer/IUIRenderer.h>
#include <CryString/CryString.h>

#include <memory>
#include <map>
#include <vector>

struct IRenderer;
struct ITexture;

namespace Cry::GameUI
{
class CFontAtlas;
struct SCanvas;
struct SElement;
struct SElementState;

class CCanvasRenderer
{
public:
	CCanvasRenderer();
	~CCanvasRenderer();

	bool Render(SCanvas& canvas, const Vec2& clientSize, IRenderer& renderer, IUIRenderer& ui,
	            const SUIDisplayContext& output, TUIRenderTargetHandle target = 0);
	void ReleaseResources();

private:
	void AddQuad(const Vec2& position, const Vec2& size, uint32 color, const Vec2& uvMin,
	             const Vec2& uvMax, EUIShaderVariant shader, const SUIScissorRect& clip, TUITextureHandle texture = 0);
	void AddQuad(const SUIVertex (&vertices)[4], EUIShaderVariant shader, const SUIScissorRect& clip,
	             TUITextureHandle texture = 0);
	void AddImage(IRenderer& renderer, const SElement& element, const Vec2& position, const Vec2& size,
	              float scale, uint32 color, const SUIScissorRect& clip);
	void AddText(const SCanvas& canvas, const Vec2& position, const Vec2& size, const string& text,
	             float fontSize, uint32 color, bool centered, const SUIScissorRect* clipOverride = nullptr);
	void AddTextField(const SCanvas& canvas, const SElement& element, SElementState& state, const Vec2& position,
	                  const Vec2& size, const SUIScissorRect& clip, uint32 textColor, bool focused, float now);
	void AddListRow(const SCanvas& canvas, const SElement& list, SElementState& state, size_t index,
	                const Vec2& position, const Vec2& size, const SUIScissorRect& clip, IRenderer& renderer,
	                float opacity);
	Vec2 ToOutputPixels(const Vec2& position) const;
	SUIScissorRect Clip(const Vec2& position, const Vec2& size) const;

	std::map<string, std::unique_ptr<CFontAtlas>> m_fonts;
	CFontAtlas*                   m_font = nullptr;
	std::map<string, _smart_ptr<ITexture>> m_images;
	uint32                         m_imageGeneration = 0;
	std::vector<SUIVertex>         m_vertices;
	std::vector<uint32>            m_indices;
	std::vector<SUIDrawCommand>    m_commands;
	Vec2                           m_pixelsPerClientUnit = Vec2(1.0f, 1.0f);
	uint64                         m_frameId = 0;
};
}
