#pragma once

#include <string>

namespace Cry::FairyGUI
{
class CAssetPath
{
public:
	static bool Normalize(const char* path, std::string& outPath);
};
}
