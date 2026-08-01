#include "PackageAssetProvider.h"

#include "AssetPath.h"
#include "../Package/PackageRegistry.h"
#include "../../Format/ByteBuffer.h"

namespace Cry::FairyGUI
{
bool CPackageAssetProvider::ResolveUrl(const std::string& url, CUIPackage& currentPackage,
	CUIPackage*& outPackage, const Format::FPackageItem*& outItem) const
{
	outPackage = nullptr;
	outItem = nullptr;
	if (url.compare(0, 5, "ui://") != 0) return false;
	const size_t separator = url.find('/', 5);
	if (separator != std::string::npos)
	{
		const std::string packageName = url.substr(5, separator - 5);
		outPackage = packageName.empty() || packageName == currentPackage.Name()
			? &currentPackage : m_pPackages != nullptr ? m_pPackages->FindByName(packageName) : nullptr;
		if (outPackage != nullptr) outItem = outPackage->FindItemByName(url.substr(separator + 1).c_str());
	}
	else if (url.size() > 13)
	{
		const std::string packageId = url.substr(5, 8);
		outPackage = packageId == currentPackage.Id() ? &currentPackage
			: m_pPackages != nullptr ? m_pPackages->FindById(packageId) : nullptr;
		if (outPackage != nullptr) outItem = outPackage->FindItemById(url.substr(13).c_str());
	}
	return outPackage != nullptr && outItem != nullptr;
}

bool CPackageAssetProvider::ResolveAtlas(const CUIPackage& package,
	const Format::FPackageItem& image, const Format::FAtlasSprite*& outSprite,
	const Format::FPackageItem*& outAtlas, std::string& outLogicalPath) const
{
	outSprite = nullptr;
	outAtlas = nullptr;
	outLogicalPath.clear();
	for (const Format::FAtlasSprite& sprite : package.Data().sprites)
	{
		if (sprite.itemId != image.id) continue;
		const Format::FPackageItem* pAtlas = package.FindItemById(sprite.atlasId.c_str());
		if (pAtlas == nullptr || pAtlas->file.empty()) return false;
		std::string combined = package.Path();
		const size_t separator = combined.find_last_of("/\\");
		combined = separator == std::string::npos ? pAtlas->file
			: combined.substr(0, separator + 1) + pAtlas->file;
		if (!CAssetPath::Normalize(combined.c_str(), outLogicalPath)) return false;
		outSprite = &sprite;
		outAtlas = pAtlas;
		return true;
	}
	return false;
}

bool CPackageAssetProvider::ResolveInlineImage(const CUIPackage& package,
	const Format::FPackageItem& item, const Format::FAtlasSprite*& outSprite,
	const Format::FPackageItem*& outAtlas, std::string& outLogicalPath,
	FVec2& outSize) const
{
	outSprite = nullptr;
	outAtlas = nullptr;
	outLogicalPath.clear();
	outSize = { static_cast<float>(item.width), static_cast<float>(item.height) };
	if (item.type == Format::EWirePackageItemType::Image)
	{
		if (!ResolveAtlas(package, item, outSprite, outAtlas, outLogicalPath)) return false;
		if (outSprite->originalSize.width > 0 && outSprite->originalSize.height > 0)
		{
			outSize = { static_cast<float>(outSprite->originalSize.width),
				static_cast<float>(outSprite->originalSize.height) };
		}
		return true;
	}
	if (item.type != Format::EWirePackageItemType::MovieClip || !item.rawData.IsValid())
		return false;

	Format::CByteBuffer buffer(item.rawData);
	buffer.SetVersion(package.Data().header.version);
	buffer.SetStringTable(&package.Data().stringTable);
	auto found = buffer.SeekBlock(0, 1);
	if (!found || !found.Value()) return false;
	auto frameCount = buffer.ReadI16();
	if (!frameCount || frameCount.Value() <= 0) return false;
	auto recordSize = buffer.ReadU16();
	if (!recordSize || recordSize.Value() > buffer.Remaining()) return false;
	const size_t recordEnd = buffer.Position() + recordSize.Value();
	auto x = buffer.ReadI32();
	auto y = buffer.ReadI32();
	auto width = buffer.ReadI32();
	auto height = buffer.ReadI32();
	auto additionalDelay = buffer.ReadI32();
	auto spriteId = buffer.ReadStringRef();
	if (!x || !y || !width || !height || !additionalDelay || !spriteId
		|| buffer.Position() > recordEnd || width.Value() <= 0 || height.Value() <= 0)
		return false;

	for (const Format::FAtlasSprite& sprite : package.Data().sprites)
	{
		if (sprite.itemId != spriteId.Value()) continue;
		const Format::FPackageItem* pAtlas = package.FindItemById(sprite.atlasId.c_str());
		if (pAtlas == nullptr || pAtlas->file.empty()) return false;
		std::string combined = package.Path();
		const size_t separator = combined.find_last_of("/\\");
		combined = separator == std::string::npos ? pAtlas->file
			: combined.substr(0, separator + 1) + pAtlas->file;
		if (!CAssetPath::Normalize(combined.c_str(), outLogicalPath)) return false;
		outSprite = &sprite;
		outAtlas = pAtlas;
		return true;
	}
	return false;
}

FRect CPackageAssetProvider::CalculateAtlasUv(const Format::FAtlasSprite& sprite,
	const Format::FPackageItem& atlas)
{
	if (atlas.width <= 0 || atlas.height <= 0)
		return { 0.0f, 0.0f, 1.0f, 1.0f };
	// FairyGUI records a rotated sprite's logical width/height. Its physical
	// footprint in the atlas has those dimensions exchanged.
	const int32_t physicalWidth = sprite.rotated ? sprite.rect.height : sprite.rect.width;
	const int32_t physicalHeight = sprite.rotated ? sprite.rect.width : sprite.rect.height;
	return { static_cast<float>(sprite.rect.x) / atlas.width,
		static_cast<float>(sprite.rect.y) / atlas.height,
		static_cast<float>(physicalWidth) / atlas.width,
		static_cast<float>(physicalHeight) / atlas.height };
}
}
