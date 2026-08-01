#include "GMovieClip.h"

#include "../Package/UIPackage.h"
#include "../Resources/PackageAssetProvider.h"
#include "../../Format/ByteBuffer.h"

#include <algorithm>

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeMovieColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f, ((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f, (color & 0xffu) / 255.0f };
}

std::string AtlasPath(const CUIPackage& package, const Format::FPackageItem& atlas)
{
	std::string path = package.Path();
	const size_t separator = path.find_last_of("/\\");
	path = separator == std::string::npos ? atlas.file : path.substr(0, separator + 1) + atlas.file;
	std::replace(path.begin(), path.end(), '\\', '/');
	return path;
}
}

CGMovieClip::CGMovieClip(CUIContext& context)
	: CGObject(context, EObjectType::MovieClip, std::make_shared<CImageNode>())
{
	SetTouchable(false);
	m_context.RegisterMovieClip(GetHandle());
}

Format::TResult<void> CGMovieClip::SetupResource(const CUIPackage& package,
	const Format::FPackageItem& item)
{
	Format::CByteBuffer buffer(item.rawData);
	buffer.SetVersion(package.Data().header.version);
	buffer.SetStringTable(&package.Data().stringTable);
	auto found = buffer.SeekBlock(0, 0);
	if (!found || !found.Value())
		return Format::TResult<void>::Failure(found ? Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidOffset, item.rawData.Offset(), "movie clip timing block is missing") : found.Error());
	auto interval = buffer.ReadI32();
	auto swing = buffer.ReadBool();
	auto repeatDelay = buffer.ReadI32();
	if (!interval || interval.Value() < 0 || !swing || !repeatDelay || repeatDelay.Value() < 0)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "movie clip timing is invalid"));
	m_interval = std::max(0.001f, interval.Value() / 1000.0f);
	m_swing = swing.Value();
	m_repeatDelay = repeatDelay.Value() / 1000.0f;

	found = buffer.SeekBlock(0, 1);
	if (!found || !found.Value())
		return Format::TResult<void>::Failure(found ? Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidOffset, item.rawData.Offset(), "movie clip frame block is missing") : found.Error());
	auto frameCount = buffer.ReadI16();
	if (!frameCount || frameCount.Value() < 0 || frameCount.Value() > 10000)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset(), "movie clip frame count is invalid"));
	m_frames.reserve(static_cast<size_t>(frameCount.Value()));
	for (int32_t frameIndex = 0; frameIndex < frameCount.Value(); ++frameIndex)
	{
		auto recordSize = buffer.ReadU16();
		if (!recordSize || recordSize.Value() > buffer.Remaining())
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::InvalidLength, buffer.AbsoluteOffset(), "movie clip frame exceeds its block"));
		const size_t recordEnd = buffer.Position() + recordSize.Value();
		auto x = buffer.ReadI32(); auto y = buffer.ReadI32();
		auto width = buffer.ReadI32(); auto height = buffer.ReadI32();
		auto additionalDelay = buffer.ReadI32(); auto spriteId = buffer.ReadStringRef();
		if (!x || !y || !width || !height || !additionalDelay || !spriteId)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "movie clip frame is truncated"));
		FFrame frame;
		frame.additionalDelay = std::max(0, additionalDelay.Value()) / 1000.0f;
		frame.region.originalSize = { static_cast<float>(item.width), static_cast<float>(item.height) };
		frame.region.offset = { static_cast<float>(x.Value()), static_cast<float>(y.Value()) };
		frame.region.packedSize = { static_cast<float>(width.Value()), static_cast<float>(height.Value()) };
		frame.region.trimmed = x.Value() != 0 || y.Value() != 0
			|| width.Value() != item.width || height.Value() != item.height;
		for (const Format::FAtlasSprite& sprite : package.Data().sprites)
		{
			if (sprite.itemId != spriteId.Value()) continue;
			const Format::FPackageItem* pAtlas = package.FindItemById(sprite.atlasId.c_str());
			if (pAtlas != nullptr && pAtlas->width > 0 && pAtlas->height > 0)
			{
				frame.region.uv = CPackageAssetProvider::CalculateAtlasUv(sprite, *pAtlas);
				frame.region.rotated = sprite.rotated;
				if (!pAtlas->file.empty() && m_context.Services().pTextureProvider != nullptr)
				{
					const FTextureHandle texture = m_context.Services().pTextureProvider->RequestTexture(
						{ AtlasPath(package, *pAtlas), true });
					frame.region.texture = texture;
					if (texture != 0) m_ownedTextures.push_back(texture);
				}
			}
			break;
		}
		m_frames.push_back(frame);
		auto positioned = buffer.SetPosition(recordEnd);
		if (!positioned) return positioned;
	}
	SetSize(static_cast<float>(item.width), static_cast<float>(item.height));
	ApplyFrame();
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGMovieClip::SetupMovieClip(const Format::FBufferView& data,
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
		SetColor(DecodeMovieColor(color.Value()));
	}
	auto flip = buffer.ReadU8(); auto frame = buffer.ReadI32(); auto playing = buffer.ReadBool();
	if (!flip || flip.Value() > 3 || !frame || !playing)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "movie clip object setup is invalid"));
	ImageNode()->SetFlip(flip.Value() == 1 || flip.Value() == 3, flip.Value() == 2 || flip.Value() == 3);
	SetFrame(frame.Value());
	SetPlaying(playing.Value());
	return Format::TResult<void>::Success();
}

void CGMovieClip::SetFrame(int32_t frame)
{
	if (m_frames.empty()) { m_frame = 0; return; }
	m_frame = std::max<int32_t>(0, std::min<int32_t>(frame, static_cast<int32_t>(m_frames.size() - 1)));
	m_elapsed = 0.0f;
	ApplyFrame();
}

void CGMovieClip::ApplyFrame()
{
	if (!m_frames.empty() && m_frame >= 0 && static_cast<size_t>(m_frame) < m_frames.size())
		ImageNode()->SetTextureRegion(m_frames[static_cast<size_t>(m_frame)].region);
}

void CGMovieClip::Advance(float deltaTime)
{
	deltaTime *= std::max(0.0f, m_timeScale);
	if (!m_playing || m_frames.size() < 2 || deltaTime <= 0.0f) return;
	m_elapsed += deltaTime;
	for (uint32_t guard = 0; guard < 10000; ++guard)
	{
		const FFrame& current = m_frames[static_cast<size_t>(m_frame)];
		const float duration = m_interval + current.additionalDelay
			+ (m_frame == 0 && m_repeatedCount > 0 ? m_repeatDelay : 0.0f);
		if (m_elapsed < duration) break;
		m_elapsed -= duration;
		m_frame += m_direction;
		if (m_swing)
		{
			if (m_frame >= static_cast<int32_t>(m_frames.size()))
			{
				m_frame = std::max<int32_t>(0, static_cast<int32_t>(m_frames.size()) - 2);
				m_direction = -1;
			}
			else if (m_frame < 0)
			{
				m_frame = std::min<int32_t>(1, static_cast<int32_t>(m_frames.size()) - 1);
				m_direction = 1;
				++m_repeatedCount;
			}
		}
		else if (m_frame >= static_cast<int32_t>(m_frames.size()))
		{
			m_frame = 0;
			++m_repeatedCount;
		}
		ApplyFrame();
	}
}

void CGMovieClip::OnDispose()
{
	m_context.UnregisterMovieClip(GetHandle());
	if (m_context.Services().pTextureProvider != nullptr)
		for (FTextureHandle texture : m_ownedTextures)
			if (texture != 0) m_context.Services().pTextureProvider->ReleaseTexture(texture);
	m_ownedTextures.clear();
	m_frames.clear();
}
}
