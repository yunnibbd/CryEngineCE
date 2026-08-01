#pragma once

#include "../Foundation/UIMath.h"

#include <string>

namespace Cry::FairyGUI
{
class CPackageRegistry;
class CUIPackage;
namespace Format
{
struct FAtlasSprite;
struct FPackageItem;
}

class CPackageAssetProvider
{
public:
	explicit CPackageAssetProvider(CPackageRegistry* pPackages = nullptr)
		: m_pPackages(pPackages) {}

	bool ResolveUrl(const std::string& url, CUIPackage& currentPackage,
		CUIPackage*& outPackage, const Format::FPackageItem*& outItem) const;
	bool ResolveAtlas(const CUIPackage& package, const Format::FPackageItem& image,
		const Format::FAtlasSprite*& outSprite, const Format::FPackageItem*& outAtlas,
		std::string& outLogicalPath) const;
	bool ResolveInlineImage(const CUIPackage& package, const Format::FPackageItem& item,
		const Format::FAtlasSprite*& outSprite, const Format::FPackageItem*& outAtlas,
		std::string& outLogicalPath, FVec2& outSize) const;
	static FRect CalculateAtlasUv(const Format::FAtlasSprite& sprite,
		const Format::FPackageItem& atlas);

private:
	CPackageRegistry* m_pPackages = nullptr;
};
}
