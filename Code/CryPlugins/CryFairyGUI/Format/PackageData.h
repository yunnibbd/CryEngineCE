#pragma once

#include "FuiWireEnums.h"
#include "OwnedBuffer.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI::Format
{
struct FIntRect
{
	int32_t x = 0;
	int32_t y = 0;
	int32_t width = 0;
	int32_t height = 0;
};

struct FIntSize
{
	int32_t width = 0;
	int32_t height = 0;
};

struct FIntPoint
{
	int32_t x = 0;
	int32_t y = 0;
};

struct FPackageHeader
{
	int32_t version = 0;
	bool compressed = false;
	std::string id;
	std::string name;
};

struct FPackageDependency
{
	std::string id;
	std::string name;
};

struct FPackageItem
{
	EWirePackageItemType type = EWirePackageItemType::Unknown;
	EWireObjectType objectType = EWireObjectType::Component;
	std::string id;
	std::string name;
	std::string file;
	int32_t width = 0;
	int32_t height = 0;
	bool exported = false;
	bool scaleByTile = false;
	bool hasScale9Grid = false;
	FIntRect scale9Grid;
	int32_t tileGridIndex = 0;
	bool smoothing = false;
	float skeletonAnchorX = 0.0f;
	float skeletonAnchorY = 0.0f;
	std::string branchName;
	std::vector<std::string> branches;
	std::vector<std::string> highResolution;
	FBufferView rawData;
	FBufferView hitTestData;
};

struct FAtlasSprite
{
	std::string itemId;
	std::string atlasId;
	FIntRect rect;
	bool rotated = false;
	FIntPoint offset;
	FIntSize originalSize;
};

struct FPackageData
{
	FPackageHeader header;
	std::vector<FPackageDependency> dependencies;
	std::vector<FPackageItem> items;
	std::vector<FAtlasSprite> sprites;
	std::vector<std::string> stringTable;
	std::vector<std::string> branches;
	std::unordered_map<std::string, size_t> itemById;
	std::unordered_map<std::string, size_t> itemByName;
	FBufferView source;

	const FPackageItem* FindItemById(const std::string& id) const
	{
		const auto it = itemById.find(id);
		return it != itemById.end() ? &items[it->second] : nullptr;
	}
};
}
