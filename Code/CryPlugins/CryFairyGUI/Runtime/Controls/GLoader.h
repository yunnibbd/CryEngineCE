#pragma once

#include "GObject.h"
#include "../Display/Container.h"
#include "../Display/ImageNode.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

#include <string>
#include <memory>

namespace Cry::FairyGUI
{
class CPackageRegistry;

class CGLoader final : public CGObject
{
public:
	explicit CGLoader(CUIContext& context);
	~CGLoader() override;

	Format::TResult<void> SetupLoader(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	void SetSize(float width, float height) override;
	void SetIcon(const char* packageUrl) override;
	Format::TResult<void> SetUrl(std::string url);
	Format::TResult<void> RefreshContent();
	void SetPackageRegistry(CPackageRegistry* pPackages) { m_pPackages = pPackages; }
	const std::string& Url() const { return m_url; }
	const Format::FFuiError& LastLoadError() const { return m_lastLoadError; }
	CImageNode* ImageNode() const { return m_imageNode.get(); }
	CGObject* Content() const { return m_loadedContent.get(); }
	bool SetTexturePath(const char* path, bool premultipliedAlpha = true);
	bool SetFillMode(uint8_t fillMode);
	void RefreshLayout();

	uint8_t HorizontalAlign() const { return m_horizontalAlign; }
	uint8_t VerticalAlign() const { return m_verticalAlign; }
	uint8_t FillMode() const { return m_fillMode; }
	bool ShrinkOnly() const { return m_shrinkOnly; }
	bool AutoSize() const { return m_autoSize; }
	bool ShowErrorSign() const { return m_showErrorSign; }
	bool IsPlaying() const { return m_playing; }
	int32_t Frame() const { return m_frame; }
	void SetPlaying(bool playing);
	void SetFrame(int32_t frame);
	void SetColor(const FColor& color);
	void SetTimeScale(float timeScale);
	float TimeScale() const { return m_timeScale; }

protected:
	void OnDispose() override;

private:
	void ClearLoadedContent();
	std::string m_url;
	CPackageRegistry* m_pPackages = nullptr;
	std::shared_ptr<CContainer> m_container;
	std::shared_ptr<CImageNode> m_imageNode;
	std::unique_ptr<CGObject> m_loadedContent;
	FTextureResourceHandle m_textureResource;
	Format::FFuiError m_lastLoadError;
	uint8_t m_horizontalAlign = 0;
	uint8_t m_verticalAlign = 0;
	uint8_t m_fillMode = 0;
	bool m_shrinkOnly = false;
	bool m_autoSize = false;
	bool m_showErrorSign = true;
	bool m_playing = true;
	int32_t m_frame = 0;
	float m_timeScale = 1.0f;
};
}
