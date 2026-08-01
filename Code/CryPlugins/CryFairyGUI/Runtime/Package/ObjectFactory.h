#pragma once

#include "../../Format/FuiFormat.h"
#include "PackageRegistry.h"
#include "../Controls/GObject.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Cry::FairyGUI
{
class CGComponent;
class CGImage;
class CGList;
class CGLoader;
class CGTree;
class CImageNode;

class CObjectFactory
{
public:
	CObjectFactory(CUIContext& context, CPackageRegistry& packages,
		uint32_t maximumNestedDepth = Format::kDefaultMaximumNestedDepth)
		: m_context(context)
		, m_packages(packages)
		, m_maximumNestedDepth(maximumNestedDepth != 0 ? maximumNestedDepth : 1)
	{
	}

	Format::TResult<std::unique_ptr<CGObject>> Create(CUIPackage& package, const Format::FPackageItem& item);
	Format::TResult<std::unique_ptr<CGObject>> Create(CUIPackage& package, const char* resourceName);
	Format::TResult<std::unique_ptr<CGObject>> CreateFromUrl(CUIPackage& currentPackage,
		const char* packageUrl);
	bool CanonicalizeUrl(CUIPackage& currentPackage, const char* packageUrl,
		std::string& outCanonicalUrl) const;

private:
	using FConstructionKey = std::pair<std::string, std::string>;
	Format::TResult<std::unique_ptr<CGObject>> CreateItem(CUIPackage& package,
		const Format::FPackageItem& item, std::vector<FConstructionKey>& stack);
	std::unique_ptr<CGObject> CreateByType(EObjectType type);
	Format::TResult<void> ConstructComponent(CGComponent& component, CUIPackage& package,
		const Format::FPackageItem& item, std::vector<FConstructionKey>& stack);
	Format::TResult<void> ApplySetup(CGObject& object, const Format::FBufferView& setupData,
		const Format::FPackageData& packageData);
	Format::TResult<void> ApplyAfterSetup(CGObject& object, CGComponent& parent,
		const Format::FBufferView& setupData, const Format::FPackageData& packageData);
	Format::TResult<void> ApplyGears(CGObject& object, const Format::FBufferView& setupData,
		const Format::FPackageData& packageData);
	Format::TResult<void> ApplyTypeSetup(CGObject& object, const Format::FBufferView& setupData,
		CUIPackage& package, std::vector<FConstructionKey>& stack);
	Format::TResult<void> PopulateList(CGList& list, const Format::FBufferView& setupData,
		CUIPackage& package, std::vector<FConstructionKey>& stack);
	Format::TResult<void> PopulateTree(CGTree& tree, const Format::FBufferView& setupData,
		CUIPackage& package, std::vector<FConstructionKey>& stack);
	Format::TResult<void> BuildComboDropdown(class CGComboBox& combo, CUIPackage& package,
		std::vector<FConstructionKey>& stack);
	Format::TResult<void> BuildScrollBars(CGComponent& component, CUIPackage& package,
		std::vector<FConstructionKey>& stack);
	bool ResolvePackageUrl(const std::string& url, CUIPackage& currentPackage,
		CUIPackage*& outPackage, const Format::FPackageItem*& outItem) const;
	void InitializeImage(CGImage& image, const CUIPackage& package, const Format::FPackageItem& item);
	Format::TResult<void> InitializeLoader(CGLoader& loader);
	void InitializeImageRegion(CImageNode& imageNode, const CUIPackage& package,
		const Format::FPackageItem& item, std::string& outTexturePath) const;
	static EObjectType ToRuntimeType(Format::EWireObjectType type);
	static EObjectType ToRuntimeType(uint8_t type);

	CUIContext& m_context;
	CPackageRegistry& m_packages;
	uint32_t m_maximumNestedDepth = Format::kDefaultMaximumNestedDepth;
};
}
