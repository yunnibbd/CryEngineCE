#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Format
{
enum class EFuiErrorCode : uint16_t
{
	None,
	UnexpectedEnd,
	InvalidMagic,
	UnsupportedVersion,
	UnsupportedCompression,
	InvalidOffset,
	InvalidCount,
	InvalidLength,
	InvalidStringIndex,
	InvalidUtf8,
	DuplicateId,
	MissingReference,
	UnsupportedItemType,
	MalformedRecord,
	IoError
};

struct FFuiError
{
	EFuiErrorCode code = EFuiErrorCode::None;
	size_t offset = 0;
	int block = -1;
	std::string path;
	std::string packageId;
	std::string itemId;
	std::string message;
	std::vector<std::string> context;

	bool HasError() const { return code != EFuiErrorCode::None; }
};

inline FFuiError MakeFuiError(EFuiErrorCode code, size_t offset, const char* message)
{
	FFuiError error;
	error.code = code;
	error.offset = offset;
	error.message = message != nullptr ? message : "";
	return error;
}
}
