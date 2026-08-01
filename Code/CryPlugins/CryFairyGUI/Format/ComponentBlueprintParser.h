#pragma once

#include "ComponentBlueprint.h"
#include "PackageData.h"
#include "Result.h"

namespace Cry::FairyGUI::Format
{
class CComponentBlueprintParser
{
public:
	static TResult<FComponentBlueprint> Parse(
		const FPackageData& package,
		const FPackageItem& item);
};
}
