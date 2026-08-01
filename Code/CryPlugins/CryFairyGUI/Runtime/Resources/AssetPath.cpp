#include "AssetPath.h"

#include <cctype>
#include <vector>

namespace Cry::FairyGUI
{
bool CAssetPath::Normalize(const char* path, std::string& outPath)
{
	outPath.clear();
	if (path == nullptr || path[0] == '\0')
	{
		return false;
	}
	std::string source(path);
	for (char& value : source)
	{
		if (value == '\\') value = '/';
	}
	if (source[0] == '/' || (source.size() >= 2 && std::isalpha(static_cast<unsigned char>(source[0]))
		&& source[1] == ':'))
	{
		return false;
	}
	std::vector<std::string> segments;
	for (size_t start = 0; start <= source.size();)
	{
		const size_t end = source.find('/', start);
		const std::string segment = source.substr(start,
			end == std::string::npos ? std::string::npos : end - start);
		if (!segment.empty() && segment != ".")
		{
			if (segment == "..") return false;
			segments.push_back(segment);
		}
		if (end == std::string::npos) break;
		start = end + 1;
	}
	for (const std::string& segment : segments)
	{
		if (!outPath.empty()) outPath.push_back('/');
		outPath += segment;
	}
	return !outPath.empty();
}
}
