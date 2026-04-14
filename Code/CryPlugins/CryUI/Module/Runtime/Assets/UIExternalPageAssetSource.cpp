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

} // namespace

bool CUIExternalPageAssetSource::LoadPageAsset(const std::string& pageId, FUIPageAsset& outAsset) const
{
	auto it = m_pageFiles.find(pageId);
	if (it == m_pageFiles.end())
	{
		CryLogAlways("[CryUI] External page mapping not found for pageId: %s", pageId.c_str());
		return false;
	}

	CryLogAlways(
		"[CryUI] Try load external page asset: pageId=%s, file=%s",
		pageId.c_str(),
		it->second.c_str());

	return LoadPageAssetFromFile(it->second, outAsset);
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

			currentSection = ESection::None;
			currentNodeId.clear();
			continue;
		}

		const size_t eqPos = line.find('=');
		if (eqPos == std::string::npos)
		{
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
			continue;
		}

		if (currentSection == ESection::Node)
		{
			auto itNode = nodes.find(currentNodeId);
			if (itNode == nodes.end())
			{
				continue;
			}

			FUIAssetNodeDesc& node = itNode->second;

			if (key == "parent")
			{
				parentByNodeId[currentNodeId] = value;
			}
			else if (key == "type")
			{
				node.type = ParseWidgetType(value);
			}
			else if (key == "visible")
			{
				bool bVisible = true;
				if (ParseBool(value, bVisible))
				{
					node.visible = bVisible;
				}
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
				node.text = value;
			}
			else if (key == "percent")
			{
				float percent = 0.0f;
				if (ParseFloat(value, percent))
				{
					node.percent = percent;
				}
			}
			else if (key == "padding")
			{
				FMargin padding;
				if (ParseMargin(value, padding))
				{
					node.padding = padding;
				}
			}
			else if (key == "desired_size")
			{
				FVector2f size;
				if (ParseVector2(value, size))
				{
					node.desiredSize = size;
				}
			}
			else if (key == "slot")
			{
				node.slot.type = ParseSlotType(value);
			}
			else if (key == "margin")
			{
				FMargin margin;
				if (ParseMargin(value, margin))
				{
					node.slot.box.margin = margin;
				}
			}
			else if (key == "size_rule")
			{
				node.slot.box.sizeRule = ParseSizeRule(value);
			}
			else if (key == "fill_weight")
			{
				float weight = 1.0f;
				if (ParseFloat(value, weight))
				{
					node.slot.box.fillWeight = weight;
				}
			}
			else if (key == "position")
			{
				FVector2f pos;
				if (ParseVector2(value, pos))
				{
					node.slot.canvas.position = pos;
				}
			}
			else if (key == "size")
			{
				FVector2f size;
				if (ParseVector2(value, size))
				{
					node.slot.canvas.size = size;
				}
			}
			else if (key == "anchor")
			{
				FVector2f anchor;
				if (ParseVector2(value, anchor))
				{
					node.slot.canvas.anchor = anchor;
				}
			}
			else if (key == "alignment")
			{
				FVector2f alignment;
				if (ParseVector2(value, alignment))
				{
					node.slot.canvas.alignment = alignment;
				}
			}
			else if (key == "z")
			{
				int zOrder = 0;
				if (ParseInt(value, zOrder))
				{
					node.slot.canvas.zOrder = zOrder;
				}
			}
		}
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
		CryLogAlways("[CryUI] Root node '%s' not found in external UI page file: %s", rootNodeId.c_str(), filePath.c_str());
		return false;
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
	outAsset = parsedAsset;
	return true;
}

}