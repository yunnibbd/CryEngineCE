#include "GImage.h"

#include "../../Format/ByteBuffer.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeImageColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f, ((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f, (color & 0xffu) / 255.0f };
}

Format::TResult<void> InvalidImageSetup(const Format::FBufferView& data, const char* message)
{
	return Format::TResult<void>::Failure(
		Format::MakeFuiError(Format::EFuiErrorCode::MalformedRecord, data.Offset(), message));
}
}

CGImage::CGImage(CUIContext& context)
	: CGObject(context, EObjectType::Image, std::make_shared<CImageNode>())
{
}

Format::TResult<void> CGImage::SetupImage(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 5);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();

	auto hasColor = buffer.ReadBool();
	if (!hasColor) return Format::TResult<void>::Failure(hasColor.Error());
	if (hasColor.Value())
	{
		auto color = buffer.ReadU32();
		if (!color) return Format::TResult<void>::Failure(color.Error());
		ImageNode()->SetColor(DecodeImageColor(color.Value()));
	}
	auto flip = buffer.ReadU8();
	if (!flip) return Format::TResult<void>::Failure(flip.Error());
	if (flip.Value() > 3) return InvalidImageSetup(data, "image flip mode is out of range");
	ImageNode()->SetFlip(flip.Value() == 1 || flip.Value() == 3,
		flip.Value() == 2 || flip.Value() == 3);

	auto fillMethod = buffer.ReadU8();
	if (!fillMethod) return Format::TResult<void>::Failure(fillMethod.Error());
	if (fillMethod.Value() > static_cast<uint8_t>(EFillMethod::Radial360))
		return InvalidImageSetup(data, "image fill method is out of range");
	if (fillMethod.Value() == 0)
	{
		ImageNode()->SetFill(EFillMethod::None, 0, true, 1.0f);
		return Format::TResult<void>::Success();
	}
	auto origin = buffer.ReadU8();
	auto clockwise = buffer.ReadBool();
	auto amount = buffer.ReadF32();
	if (!origin || !clockwise || !amount)
		return InvalidImageSetup(data, "image fill setup is truncated");
	const EFillMethod method = static_cast<EFillMethod>(fillMethod.Value());
	const uint8_t maximumOrigin = method == EFillMethod::Horizontal || method == EFillMethod::Vertical ? 1 : 3;
	if (origin.Value() > maximumOrigin) return InvalidImageSetup(data, "image fill origin is out of range");
	if (!std::isfinite(amount.Value())) return InvalidImageSetup(data, "image fill amount is not finite");
	ImageNode()->SetFill(method, origin.Value(), clockwise.Value(),
		std::max(0.0f, std::min(1.0f, amount.Value())));
	return Format::TResult<void>::Success();
}

bool CGImage::SetTexturePath(const char* path, bool premultipliedAlpha)
{
	if (path == nullptr || path[0] == '\0')
	{
		return false;
	}
	FTextureHandle texture = 0;
	FTextureResourceHandle resource = m_context.Textures().Acquire(path, premultipliedAlpha, texture);
	if (!resource.IsValid())
	{
		return false;
	}
	m_context.Textures().Release(m_textureResource);
	m_textureResource = resource;
	FTextureRegion region = ImageNode()->TextureRegion();
	region.texture = texture;
	ImageNode()->SetTextureRegion(region);
	return true;
}

void CGImage::OnDispose()
{
	m_context.Textures().Release(m_textureResource);
}
}
