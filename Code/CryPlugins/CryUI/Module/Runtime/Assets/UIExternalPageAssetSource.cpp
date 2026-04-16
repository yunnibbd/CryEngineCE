#include "StdAfx.h"
#include "UIExternalPageAssetSource.h"

#include <CrySystem/ISystem.h>
#include <CryPak.h>

#include <sstream>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cctype>
#include <functional>

namespace CryUI
{
namespace
{

	static std::string Trim(const std::string& s)
	{
		size_t begin = 0;
		while (begin < s.size() && std::isspace(static_cast<unsigned char>(s[begin])))
		{
			++begin;
		}

		size_t end = s.size();
		while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1])))
		{
			--end;
		}

		return s.substr(begin, end - begin);
	}

	static bool StartsWith(const std::string& s, const std::string& prefix)
	{
		return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
	}

	static std::vector<std::string> Split(const std::string& s, char delim)
	{
		std::vector<std::string> parts;
		std::stringstream ss(s);
		std::string item;

		while (std::getline(ss, item, delim))
		{
			parts.push_back(Trim(item));
		}

		return parts;
	}

	static std::string UnescapeText(const std::string& s)
	{
		std::string out;
		out.reserve(s.size());

		for (size_t i = 0; i < s.size(); ++i)
		{
			const char c = s[i];
			if (c == '\\' && i + 1 < s.size())
			{
				const char n = s[i + 1];
				switch (n)
				{
				case 'n': out.push_back('\n'); ++i; continue;
				case 'r': out.push_back('\r'); ++i; continue;
				case 't': out.push_back('\t'); ++i; continue;
				case '\\': out.push_back('\\'); ++i; continue;
				default:
					out.push_back(n);
					++i;
					continue;
				}
			}

			out.push_back(c);
		}

		return out;
	}

	static bool ParseBool(const std::string& value, bool& outValue)
	{
		const std::string v = Trim(value);

		if (v == "true" || v == "1" || v == "True")
		{
			outValue = true;
			return true;
		}

		if (v == "false" || v == "0" || v == "False")
		{
			outValue = false;
			return true;
		}

		return false;
	}

	static bool ParseFloat(const std::string& value, float& outValue)
	{
		try
		{
			outValue = std::stof(Trim(value));
			return true;
		}
		catch (...)
		{
			return false;
		}
	}

	static bool ParseInt(const std::string& value, int& outValue)
	{
		try
		{
			outValue = std::stoi(Trim(value));
			return true;
		}
		catch (...)
		{
			return false;
		}
	}

	static bool ParseVector2(const std::string& value, FVector2f& outValue)
	{
		const std::vector<std::string> parts = Split(value, ',');
		if (parts.size() != 2)
		{
			return false;
		}

		float x = 0.0f;
		float y = 0.0f;
		if (!ParseFloat(parts[0], x) || !ParseFloat(parts[1], y))
		{
			return false;
		}

		outValue = FVector2f(x, y);
		return true;
	}

	static bool ParseMargin(const std::string& value, FMargin& outValue)
	{
		const std::vector<std::string> parts = Split(value, ',');
		if (parts.size() != 4)
		{
			return false;
		}

		float l = 0.0f;
		float t = 0.0f;
		float r = 0.0f;
		float b = 0.0f;

		if (!ParseFloat(parts[0], l) ||
			!ParseFloat(parts[1], t) ||
			!ParseFloat(parts[2], r) ||
			!ParseFloat(parts[3], b))
		{
			return false;
		}

		outValue = FMargin(l, t, r, b);
		return true;
	}

	static EUIAssetWidgetType ParseWidgetType(const std::string& value)
	{
		const std::string v = Trim(value);

		if (v == "Canvas")        return EUIAssetWidgetType::Canvas;
		if (v == "VerticalBox")   return EUIAssetWidgetType::VerticalBox;
		if (v == "HorizontalBox") return EUIAssetWidgetType::HorizontalBox;
		if (v == "Border")        return EUIAssetWidgetType::Border;
		if (v == "Button")        return EUIAssetWidgetType::Button;
		if (v == "TextBlock")     return EUIAssetWidgetType::TextBlock;
		if (v == "ProgressBar")   return EUIAssetWidgetType::ProgressBar;
		if (v == "Image")         return EUIAssetWidgetType::Image;

		return EUIAssetWidgetType::Unknown;
	}

	static EUIAssetSlotType ParseSlotType(const std::string& value)
	{
		const std::string v = Trim(value);

		if (v == "box")    return EUIAssetSlotType::Box;
		if (v == "canvas") return EUIAssetSlotType::Canvas;

		return EUIAssetSlotType::None;
	}

	static EUIAssetSizeRule ParseSizeRule(const std::string& value)
	{
		const std::string v = Trim(value);

		if (v == "Fill" || v == "fill")
		{
			return EUIAssetSizeRule::Fill;
		}

		return EUIAssetSizeRule::Auto;
	}

	static std::string JoinPath(const std::string& root, const std::string& relative)
	{
		if (root.empty())
		{
			return relative;
		}

		if (relative.empty())
		{
			return root;
		}

		if (root.back() == '/' || root.back() == '\\')
		{
			return root + relative;
		}

		return root + "/" + relative;
	}

} // namespace

bool CUIExternalPageAssetSource::LoadManifest(const std::string& manifestPath, const std::string& assetRoot)
{
	std::string fileText;
	if (!ReadAllTextFile(manifestPath, fileText))
	{
		CryLogAlways("[CryUI] Failed to read page manifest: %s", manifestPath.c_str());
		return false;
	}

	enum class EManifestSection
	{
		None,
		PagesLegacy,
		PageEntry
	};

	EManifestSection currentSection = EManifestSection::None;
	FUIExternalPageDesc currentDesc;
	int registeredCount = 0;

	auto CommitCurrentPage = [&]()
		{
			if (currentSection != EManifestSection::PageEntry)
			{
				return;
			}

			if (currentDesc.pageId.empty())
			{
				return;
			}

			if (currentDesc.filePath.empty())
			{
				CryLogAlways(
					"[CryUI] Manifest page missing file: pageId=%s in %s",
					currentDesc.pageId.c_str(),
					manifestPath.c_str());
				return;
			}

			RegisterPageFile(
				currentDesc.pageId,
				currentDesc.filePath,
				currentDesc.presenterId,
				currentDesc.pageType);

			++registeredCount;

			CryLogAlways(
				"[CryUI] Manifest register external page: pageId=%s, file=%s, presenter=%s, type=%s",
				currentDesc.pageId.c_str(),
				currentDesc.filePath.c_str(),
				currentDesc.presenterId.c_str(),
				currentDesc.pageType.c_str());
		};

	std::stringstream input(fileText);
	std::string line;
	int lineNumber = 0;

	while (std::getline(input, line))
	{
		++lineNumber;

		line = Trim(line);
		if (line.empty())
		{
			continue;
		}

		if (StartsWith(line, "#") || StartsWith(line, ";") || StartsWith(line, "//"))
		{
			continue;
		}

		if (line.front() == '[' && line.back() == ']')
		{
			CommitCurrentPage();

			const std::string sectionName = Trim(line.substr(1, line.size() - 2));

			if (sectionName == "Pages")
			{
				currentSection = EManifestSection::PagesLegacy;
				currentDesc = FUIExternalPageDesc{};
				continue;
			}

			if (StartsWith(sectionName, "Page:"))
			{
				currentSection = EManifestSection::PageEntry;
				currentDesc = FUIExternalPageDesc{};
				currentDesc.pageId = Trim(sectionName.substr(5));
				continue;
			}

			CryLogAlways(
				"[CryUI] Unknown manifest section '%s' at line %d in %s",
				sectionName.c_str(),
				lineNumber,
				manifestPath.c_str());

			currentSection = EManifestSection::None;
			currentDesc = FUIExternalPageDesc{};
			continue;
		}

		const size_t eqPos = line.find('=');
		if (eqPos == std::string::npos)
		{
			CryLogAlways(
				"[CryUI] Invalid manifest line without '=' at line %d in %s: %s",
				lineNumber,
				manifestPath.c_str(),
				line.c_str());
			continue;
		}

		const std::string key = Trim(line.substr(0, eqPos));
		const std::string value = Trim(line.substr(eqPos + 1));

		if (currentSection == EManifestSection::PagesLegacy)
		{
			if (key.empty() || value.empty())
			{
				CryLogAlways(
					"[CryUI] Invalid legacy manifest entry at line %d in %s",
					lineNumber,
					manifestPath.c_str());
				continue;
			}

			RegisterPageFile(key, JoinPath(assetRoot, value));
			++registeredCount;

			CryLogAlways(
				"[CryUI] Manifest register external page: pageId=%s, file=%s",
				key.c_str(),
				JoinPath(assetRoot, value).c_str());

			continue;
		}

		if (currentSection == EManifestSection::PageEntry)
		{
			if (key == "file")
			{
				currentDesc.filePath = JoinPath(assetRoot, value);
			}
			else if (key == "presenter")
			{
				currentDesc.presenterId = value;
			}
			else if (key == "type")
			{
				currentDesc.pageType = value;
			}
			else
			{
				CryLogAlways(
					"[CryUI] Unknown manifest page field '%s' at line %d in %s",
					key.c_str(),
					lineNumber,
					manifestPath.c_str());
			}
			continue;
		}

		CryLogAlways(
			"[CryUI] Manifest key/value outside known section at line %d in %s: %s=%s",
			lineNumber,
			manifestPath.c_str(),
			key.c_str(),
			value.c_str());
	}

	CommitCurrentPage();

	CryLogAlways(
		"[CryUI] External page manifest loaded: %s, count=%d",
		manifestPath.c_str(),
		registeredCount);

	return registeredCount > 0;
}

bool CUIExternalPageAssetSource::LoadPageAsset(const std::string& pageId, FUIPageAsset& outAsset) const
{
	auto it = m_pages.find(pageId);
	if (it == m_pages.end())
	{
		CryLogAlways("[CryUI] External page mapping not found for pageId: %s", pageId.c_str());
		return false;
	}

	CryLogAlways(
		"[CryUI] Try load external page asset: pageId=%s, file=%s",
		pageId.c_str(),
		it->second.filePath.c_str());

	return LoadPageAssetFromFile(it->second.filePath, outAsset);
}

bool CUIExternalPageAssetSource::ReadAllTextFile(const std::string& filePath, std::string& outText) const
{
	if (!gEnv || !gEnv->pCryPak)
	{
		CryLogAlways("[CryUI] CryPak is not available when reading page file: %s", filePath.c_str());
		return false;
	}

	FILE* file = gEnv->pCryPak->FOpen(filePath.c_str(), "rb", ICryPak::FOPEN_HINT_QUIET);
	if (!file)
	{
		CryLogAlways("[CryUI] Failed to open external UI page file via CryPak: %s", filePath.c_str());
		return false;
	}

	const size_t fileSize = gEnv->pCryPak->FGetSize(file);
	if (fileSize == 0)
	{
		gEnv->pCryPak->FClose(file);
		outText.clear();
		CryLogAlways("[CryUI] External page file is empty: %s", filePath.c_str());
		return true;
	}

	outText.resize(fileSize);

	const size_t readBytes = gEnv->pCryPak->FReadRawAll(&outText[0], fileSize, file);
	gEnv->pCryPak->FClose(file);

	if (readBytes != fileSize)
	{
		CryLogAlways(
			"[CryUI] Failed to fully read external UI page file via CryPak: %s (expected=%" PRISIZE_T ", read=%" PRISIZE_T ")",
			filePath.c_str(),
			fileSize,
			readBytes);
		return false;
	}

	if (outText.size() >= 3 &&
		static_cast<unsigned char>(outText[0]) == 0xEF &&
		static_cast<unsigned char>(outText[1]) == 0xBB &&
		static_cast<unsigned char>(outText[2]) == 0xBF)
	{
		outText.erase(0, 3);
	}

	CryLogAlways(
		"[CryUI] External page file loaded via CryPak: %s, bytes=%" PRISIZE_T,
		filePath.c_str(),
		fileSize);

	return true;
}

bool CUIExternalPageAssetSource::LoadPageAssetFromFile(const std::string& filePath, FUIPageAsset& outAsset) const
{
	std::string fileText;
	if (!ReadAllTextFile(filePath, fileText))
	{
		return false;
	}

	enum class ESection
	{
		None,
		Page,
		Node
	};

	ESection currentSection = ESection::None;
	std::string currentNodeId;

	FUIPageAsset parsedAsset;
	std::string rootNodeId;

	std::unordered_map<std::string, FUIAssetNodeDesc> nodes;
	std::unordered_map<std::string, std::string> parentByNodeId;
	std::vector<std::string> nodeOrder;

	std::stringstream input(fileText);
	std::string line;
	int lineNumber = 0;

	while (std::getline(input, line))
	{
		++lineNumber;

		line = Trim(line);
		if (line.empty())
		{
			continue;
		}

		if (StartsWith(line, "#") || StartsWith(line, ";") || StartsWith(line, "//"))
		{
			continue;
		}

		if (line.front() == '[' && line.back() == ']')
		{
			const std::string sectionName = Trim(line.substr(1, line.size() - 2));

			if (sectionName == "Page")
			{
				currentSection = ESection::Page;
				currentNodeId.clear();
				continue;
			}

			if (StartsWith(sectionName, "Node:"))
			{
				currentSection = ESection::Node;
				currentNodeId = Trim(sectionName.substr(5));

				if (currentNodeId.empty())
				{
					CryLogAlways("[CryUI] Invalid node section at line %d in %s", lineNumber, filePath.c_str());
					return false;
				}

				auto itNode = nodes.find(currentNodeId);
				if (itNode == nodes.end())
				{
					FUIAssetNodeDesc node;
					node.id = currentNodeId;
					nodes[currentNodeId] = node;
					nodeOrder.push_back(currentNodeId);
				}

				continue;
			}

			CryLogAlways(
				"[CryUI] Unknown section '%s' at line %d in %s",
				sectionName.c_str(),
				lineNumber,
				filePath.c_str());

			currentSection = ESection::None;
			currentNodeId.clear();
			continue;
		}

		const size_t eqPos = line.find('=');
		if (eqPos == std::string::npos)
		{
			CryLogAlways(
				"[CryUI] Invalid line without '=' at line %d in %s: %s",
				lineNumber,
				filePath.c_str(),
				line.c_str());
			continue;
		}

		const std::string key = Trim(line.substr(0, eqPos));
		const std::string value = Trim(line.substr(eqPos + 1));

		if (currentSection == ESection::Page)
		{
			if (key == "page_id")
			{
				parsedAsset.pageId = value;
			}
			else if (key == "root")
			{
				rootNodeId = value;
			}
			else if (key == "default_action")
			{
				parsedAsset.defaultAction = value;
			}
			else if (key == "cancel_action")
			{
				parsedAsset.cancelAction = value;
			}
			else if (key == "dialog_title")
			{
				parsedAsset.host.dialog.title = UnescapeText(value);
			}
			else if (key == "dialog_size")
			{
				FVector2f size;
				if (!ParseVector2(value, size))
				{
					CryLogAlways(
						"[CryUI] Invalid vector2 value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}

				parsedAsset.host.dialog.size = size;
			}
			else if (key == "show_title")
			{
				bool showTitle = true;
				if (!ParseBool(value, showTitle))
				{
					CryLogAlways(
						"[CryUI] Invalid bool value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}

				parsedAsset.host.dialog.showTitle = showTitle;
			}
			else if (key == "dialog_padding")
			{
				FMargin padding;
				if (!ParseMargin(value, padding))
				{
					CryLogAlways(
						"[CryUI] Invalid margin value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}

				parsedAsset.host.dialog.padding = padding;
			}
			else if (key == "title_padding")
			{
				FMargin titlePadding;
				if (!ParseMargin(value, titlePadding))
				{
					CryLogAlways(
						"[CryUI] Invalid margin value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}

				parsedAsset.host.dialog.titlePadding = titlePadding;
			}
			else
			{
				CryLogAlways(
					"[CryUI] Unknown page field '%s' at line %d in %s",
					key.c_str(),
					lineNumber,
					filePath.c_str());
			}
			continue;
		}

		if (currentSection == ESection::Node)
		{
			auto itNode = nodes.find(currentNodeId);
			if (itNode == nodes.end())
			{
				CryLogAlways(
					"[CryUI] Internal parser error: current node not found at line %d in %s",
					lineNumber,
					filePath.c_str());
				return false;
			}

			FUIAssetNodeDesc& node = itNode->second;

			if (key == "parent")
			{
				parentByNodeId[currentNodeId] = value;
			}
			else if (key == "type")
			{
				node.type = ParseWidgetType(value);
				if (node.type == EUIAssetWidgetType::Unknown)
				{
					CryLogAlways(
						"[CryUI] Unknown widget type '%s' at line %d in %s",
						value.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
			}
			else if (key == "visible")
			{
				bool bVisible = true;
				if (!ParseBool(value, bVisible))
				{
					CryLogAlways(
						"[CryUI] Invalid bool value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.visible = bVisible;
			}
			else if (key == "style")
			{
				node.styleName = value;
			}
			else if (key == "action")
			{
				node.actionName = value;
			}
			else if (key == "text")
			{
				node.text = UnescapeText(value);
			}
			else if (key == "percent")
			{
				float percent = 0.0f;
				if (!ParseFloat(value, percent))
				{
					CryLogAlways(
						"[CryUI] Invalid float value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.percent = percent;
			}
			else if (key == "padding")
			{
				FMargin padding;
				if (!ParseMargin(value, padding))
				{
					CryLogAlways(
						"[CryUI] Invalid margin value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.padding = padding;
			}
			else if (key == "desired_size")
			{
				FVector2f size;
				if (!ParseVector2(value, size))
				{
					CryLogAlways(
						"[CryUI] Invalid vector2 value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.desiredSize = size;
			}
			else if (key == "slot")
			{
				node.slot.type = ParseSlotType(value);
				if (node.slot.type == EUIAssetSlotType::None && !value.empty())
				{
					CryLogAlways(
						"[CryUI] Unknown slot type '%s' at line %d in %s",
						value.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
			}
			else if (key == "margin")
			{
				FMargin margin;
				if (!ParseMargin(value, margin))
				{
					CryLogAlways(
						"[CryUI] Invalid margin value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.slot.box.margin = margin;
			}
			else if (key == "size_rule")
			{
				node.slot.box.sizeRule = ParseSizeRule(value);
			}
			else if (key == "fill_weight")
			{
				float weight = 1.0f;
				if (!ParseFloat(value, weight))
				{
					CryLogAlways(
						"[CryUI] Invalid float value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.slot.box.fillWeight = weight;
			}
			else if (key == "position")
			{
				FVector2f pos;
				if (!ParseVector2(value, pos))
				{
					CryLogAlways(
						"[CryUI] Invalid vector2 value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.slot.canvas.position = pos;
			}
			else if (key == "size")
			{
				FVector2f size;
				if (!ParseVector2(value, size))
				{
					CryLogAlways(
						"[CryUI] Invalid vector2 value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.slot.canvas.size = size;
			}
			else if (key == "anchor")
			{
				FVector2f anchor;
				if (!ParseVector2(value, anchor))
				{
					CryLogAlways(
						"[CryUI] Invalid vector2 value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.slot.canvas.anchor = anchor;
			}
			else if (key == "alignment")
			{
				FVector2f alignment;
				if (!ParseVector2(value, alignment))
				{
					CryLogAlways(
						"[CryUI] Invalid vector2 value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.slot.canvas.alignment = alignment;
			}
			else if (key == "z")
			{
				int zOrder = 0;
				if (!ParseInt(value, zOrder))
				{
					CryLogAlways(
						"[CryUI] Invalid int value '%s' for key '%s' at line %d in %s",
						value.c_str(),
						key.c_str(),
						lineNumber,
						filePath.c_str());
					return false;
				}
				node.slot.canvas.zOrder = zOrder;
			}
			else
			{
				CryLogAlways(
					"[CryUI] Unknown node field '%s' at line %d in %s",
					key.c_str(),
					lineNumber,
					filePath.c_str());
			}
			continue;
		}

		CryLogAlways(
			"[CryUI] Key/value pair outside known section at line %d in %s: %s=%s",
			lineNumber,
			filePath.c_str(),
			key.c_str(),
			value.c_str());
	}

	if (parsedAsset.pageId.empty())
	{
		CryLogAlways("[CryUI] Missing page_id in external UI page file: %s", filePath.c_str());
		return false;
	}

	if (rootNodeId.empty())
	{
		CryLogAlways("[CryUI] Missing root in external UI page file: %s", filePath.c_str());
		return false;
	}

	if (nodes.find(rootNodeId) == nodes.end())
	{
		CryLogAlways(
			"[CryUI] Root node '%s' not found in external UI page file: %s",
			rootNodeId.c_str(),
			filePath.c_str());
		return false;
	}

	for (const std::string& nodeId : nodeOrder)
	{
		if (nodeId == rootNodeId)
		{
			continue;
		}

		auto itParent = parentByNodeId.find(nodeId);
		if (itParent == parentByNodeId.end() || itParent->second.empty())
		{
			CryLogAlways(
				"[CryUI] Node '%s' missing parent in external UI page file: %s",
				nodeId.c_str(),
				filePath.c_str());
			return false;
		}

		if (nodes.find(itParent->second) == nodes.end())
		{
			CryLogAlways(
				"[CryUI] Node '%s' references missing parent '%s' in external UI page file: %s",
				nodeId.c_str(),
				itParent->second.c_str(),
				filePath.c_str());
			return false;
		}
	}

	std::function<FUIAssetNodeDesc(const std::string&)> buildNodeTree =
		[&](const std::string& nodeId) -> FUIAssetNodeDesc
		{
			FUIAssetNodeDesc result = nodes[nodeId];
			result.children.clear();

			for (const std::string& childId : nodeOrder)
			{
				auto itParent = parentByNodeId.find(childId);
				if (itParent != parentByNodeId.end() && itParent->second == nodeId)
				{
					result.children.push_back(buildNodeTree(childId));
				}
			}

			return result;
		};

	parsedAsset.root = buildNodeTree(rootNodeId);

	CryLogAlways(
		"[CryUI] External page asset parsed successfully: pageId=%s, root=%s, file=%s",
		parsedAsset.pageId.c_str(),
		rootNodeId.c_str(),
		filePath.c_str());

	outAsset = parsedAsset;
	return true;
}

}