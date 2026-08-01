#pragma once

#include "PackageData.h"

#include <string>

namespace Cry::FairyGUI::Format
{
std::string DumpPackageAsJson(const FPackageData& package, bool pretty = true);
}
