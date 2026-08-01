#include "PackageDump.h"

namespace Cry::FairyGUI::Format
{
namespace
{
std::string EscapeJson(const std::string& value)
{
	static constexpr char Hex[] = "0123456789abcdef";
	std::string output;
	output.reserve(value.size());
	for (const unsigned char ch : value)
	{
		switch (ch)
		{
		case '\"': output += "\\\""; break;
		case '\\': output += "\\\\"; break;
		case '\b': output += "\\b"; break;
		case '\f': output += "\\f"; break;
		case '\n': output += "\\n"; break;
		case '\r': output += "\\r"; break;
		case '\t': output += "\\t"; break;
		default:
			if (ch < 0x20)
			{
				output += "\\u00";
				output.push_back(Hex[(ch >> 4) & 0x0f]);
				output.push_back(Hex[ch & 0x0f]);
			}
			else
			{
				output.push_back(static_cast<char>(ch));
			}
			break;
		}
	}
	return output;
}

const char* ItemTypeName(EWirePackageItemType type)
{
	switch (type)
	{
	case EWirePackageItemType::Image: return "image";
	case EWirePackageItemType::MovieClip: return "movieClip";
	case EWirePackageItemType::Sound: return "sound";
	case EWirePackageItemType::Component: return "component";
	case EWirePackageItemType::Atlas: return "atlas";
	case EWirePackageItemType::Font: return "font";
	case EWirePackageItemType::Swf: return "swf";
	case EWirePackageItemType::Misc: return "misc";
	case EWirePackageItemType::Spine: return "spine";
	case EWirePackageItemType::DragonBones: return "dragonBones";
	default: return "unknown";
	}
}
}

std::string DumpPackageAsJson(const FPackageData& package, bool pretty)
{
	const char* newline = pretty ? "\n" : "";
	const char* indent = pretty ? "  " : "";
	std::string output;
	output.reserve(512 + package.items.size() * 128 + package.sprites.size() * 128);
	output += '{'; output += newline;
	output += indent; output += "\"id\":\""; output += EscapeJson(package.header.id); output += "\","; output += newline;
	output += indent; output += "\"name\":\""; output += EscapeJson(package.header.name); output += "\","; output += newline;
	output += indent; output += "\"version\":"; output += std::to_string(package.header.version); output += ','; output += newline;
	output += indent; output += "\"dependencies\":[";
	for (size_t i = 0; i < package.dependencies.size(); ++i)
	{
		if (i != 0) output += ',';
		output += "{\"id\":\""; output += EscapeJson(package.dependencies[i].id);
		output += "\",\"name\":\""; output += EscapeJson(package.dependencies[i].name); output += "\"}";
	}
	output += "],"; output += newline;
	output += indent; output += "\"items\":["; output += newline;
	for (size_t i = 0; i < package.items.size(); ++i)
	{
		const FPackageItem& item = package.items[i];
		output += indent; output += indent; output += "{\"id\":\""; output += EscapeJson(item.id);
		output += "\",\"name\":\""; output += EscapeJson(item.name);
		output += "\",\"type\":\""; output += ItemTypeName(item.type);
		output += "\",\"file\":\""; output += EscapeJson(item.file);
		output += "\",\"width\":"; output += std::to_string(item.width);
		output += ",\"height\":"; output += std::to_string(item.height); output += '}';
		if (i + 1 != package.items.size()) output += ',';
		output += newline;
	}
	output += indent; output += "],"; output += newline;
	output += indent; output += "\"sprites\":[";
	for (size_t i = 0; i < package.sprites.size(); ++i)
	{
		const FAtlasSprite& sprite = package.sprites[i];
		if (i != 0) output += ',';
		output += "{\"item\":\""; output += EscapeJson(sprite.itemId);
		output += "\",\"atlas\":\""; output += EscapeJson(sprite.atlasId);
		output += "\",\"x\":"; output += std::to_string(sprite.rect.x);
		output += ",\"y\":"; output += std::to_string(sprite.rect.y);
		output += ",\"width\":"; output += std::to_string(sprite.rect.width);
		output += ",\"height\":"; output += std::to_string(sprite.rect.height);
		output += ",\"rotated\":"; output += sprite.rotated ? "true" : "false"; output += '}';
	}
	output += ']'; output += newline; output += '}'; output += newline;
	return output;
}
}
