#pragma once

#include "FuiFormat.h"
#include "PackageData.h"
#include "Result.h"

#include <string>
#include <vector>

namespace Cry::FairyGUI::Format
{
struct FPackageParserOptions
{
	FFuiLimits limits;
	EUtf8Policy utf8Policy = EUtf8Policy::Strict;
	std::string sourcePath;
	std::vector<FFuiError>* pWarnings = nullptr;
};

class CPackageParser
{
public:
	static TResult<FPackageData> Parse(
		const FOwnedBuffer& buffer,
		const FPackageParserOptions& options = {});

	static TResult<FPackageData> Parse(
		FBufferView view,
		const FPackageParserOptions& options = {});
};
}
