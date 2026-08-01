#pragma once

#include "GObject.h"
#include "../Display/ImageNode.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

namespace Cry::FairyGUI
{
class CGImage final : public CGObject
{
public:
	explicit CGImage(CUIContext& context);
	~CGImage() override { Dispose(); }
	CImageNode* ImageNode() const { return static_cast<CImageNode*>(m_displayObject.get()); }
	bool SetTexturePath(const char* path, bool premultipliedAlpha = true);
	void SetColor(const FColor& color) { ImageNode()->SetColor(color); }
	Format::TResult<void> SetupImage(const Format::FBufferView& data,
		const Format::FPackageData& packageData);

protected:
	void OnDispose() override;

private:
	FTextureResourceHandle m_textureResource;
};
}
