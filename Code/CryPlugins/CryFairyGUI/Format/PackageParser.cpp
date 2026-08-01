#include "PackageParser.h"

#include "ByteBuffer.h"
#include "FuiBlockIndex.h"

#include <limits>
#include <unordered_set>

namespace Cry::FairyGUI::Format
{
namespace
{
template<typename TValue>
TResult<TValue> FailWithPath(FFuiError error, const FPackageParserOptions& options, int block = -1)
{
	if (error.path.empty())
	{
		error.path = options.sourcePath;
	}
	if (error.block < 0)
	{
		error.block = block;
	}
	return TResult<TValue>::Failure(std::move(error));
}

TResult<void> PositionAtBlock(
	CByteBuffer& buffer,
	const FFuiBlockIndex& index,
	uint8_t block,
	bool required,
	const FPackageParserOptions& options)
{
	if (!index.HasBlock(block))
	{
		if (!required)
		{
			return TResult<void>::Success();
		}
		FFuiError error = MakeFuiError(
			EFuiErrorCode::InvalidOffset,
			buffer.View().Offset() + index.GetIndexOffset(),
			"required package block is missing");
		error.path = options.sourcePath;
		error.block = block;
		return TResult<void>::Failure(std::move(error));
	}
	auto positioned = buffer.SetPosition(index.GetBlockOffset(block));
	if (!positioned)
	{
		positioned.Error().path = options.sourcePath;
		positioned.Error().block = block;
	}
	return positioned;
}

TResult<uint32_t> ReadBoundedCount(
	CByteBuffer& buffer,
	bool wide,
	uint32_t maximum,
	const char* description,
	const FPackageParserOptions& options,
	int block)
{
	int64_t count = 0;
	if (wide)
	{
		auto value = buffer.ReadI32();
		if (!value)
		{
			return FailWithPath<uint32_t>(value.Error(), options, block);
		}
		count = value.Value();
	}
	else
	{
		auto value = buffer.ReadI16();
		if (!value)
		{
			return FailWithPath<uint32_t>(value.Error(), options, block);
		}
		count = value.Value();
	}
	if (count < 0 || static_cast<uint64_t>(count) > maximum)
	{
		FFuiError error = MakeFuiError(EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset(), description);
		return FailWithPath<uint32_t>(std::move(error), options, block);
	}
	return TResult<uint32_t>::Success(static_cast<uint32_t>(count));
}

TResult<std::vector<std::string>> ReadStringRefs(
	CByteBuffer& buffer,
	uint32_t count,
	const FPackageParserOptions& options,
	int block)
{
	std::vector<std::string> values;
	values.reserve(count);
	for (uint32_t i = 0; i < count; ++i)
	{
		auto value = buffer.ReadStringRef();
		if (!value)
		{
			return FailWithPath<std::vector<std::string>>(value.Error(), options, block);
		}
		values.push_back(value.TakeValue());
	}
	return TResult<std::vector<std::string>>::Success(std::move(values));
}

TResult<CByteBuffer> ReadRecord(
	CByteBuffer& parent,
	bool wideLength,
	const FPackageParserOptions& options,
	int block,
	size_t& outEnd)
{
	uint32_t byteCount = 0;
	if (wideLength)
	{
		auto length = parent.ReadI32();
		if (!length)
		{
			return FailWithPath<CByteBuffer>(length.Error(), options, block);
		}
		if (length.Value() < 0)
		{
			return FailWithPath<CByteBuffer>(MakeFuiError(
				EFuiErrorCode::InvalidLength,
				parent.AbsoluteOffset() - sizeof(int32_t),
				"record has a negative length"), options, block);
		}
		byteCount = static_cast<uint32_t>(length.Value());
	}
	else
	{
		auto length = parent.ReadU16();
		if (!length)
		{
			return FailWithPath<CByteBuffer>(length.Error(), options, block);
		}
		byteCount = length.Value();
	}

	const size_t start = parent.Position();
	if (byteCount > parent.Size() - start)
	{
		return FailWithPath<CByteBuffer>(MakeFuiError(
			EFuiErrorCode::InvalidLength,
			parent.AbsoluteOffset(),
			"record extends beyond the package buffer"), options, block);
	}
	outEnd = start + byteCount;
	auto record = parent.Slice(start, byteCount);
	if (!record)
	{
		return FailWithPath<CByteBuffer>(record.Error(), options, block);
	}
	return record;
}

TResult<void> ParseStringTable(
	CByteBuffer& buffer,
	const FFuiBlockIndex& blocks,
	FPackageData& package,
	const FPackageParserOptions& options)
{
	auto positioned = PositionAtBlock(buffer, blocks, 4, true, options);
	if (!positioned)
	{
		return positioned;
	}
	auto count = ReadBoundedCount(
		buffer, true, options.limits.maximumStrings, "string table count exceeds the configured limit", options, 4);
	if (!count)
	{
		return TResult<void>::Failure(count.Error());
	}
	package.stringTable.reserve(count.Value());
	for (uint32_t i = 0; i < count.Value(); ++i)
	{
		auto byteCount = buffer.ReadU16();
		if (!byteCount)
		{
			return FailWithPath<void>(byteCount.Error(), options, 4);
		}
		if (byteCount.Value() > options.limits.maximumStringBytes)
		{
			return FailWithPath<void>(MakeFuiError(
				EFuiErrorCode::InvalidLength,
				buffer.AbsoluteOffset(),
				"string exceeds the configured byte limit"), options, 4);
		}
		auto value = buffer.ReadUtf8(byteCount.Value());
		if (!value)
		{
			return FailWithPath<void>(value.Error(), options, 4);
		}
		package.stringTable.push_back(value.TakeValue());
	}
	buffer.SetStringTable(&package.stringTable);
	return TResult<void>::Success();
}

TResult<void> ParseDependencies(
	CByteBuffer& buffer,
	const FFuiBlockIndex& blocks,
	FPackageData& package,
	const FPackageParserOptions& options)
{
	auto positioned = PositionAtBlock(buffer, blocks, 0, true, options);
	if (!positioned)
	{
		return positioned;
	}
	auto count = ReadBoundedCount(
		buffer, false, options.limits.maximumDependencies, "dependency count exceeds the configured limit", options, 0);
	if (!count)
	{
		return TResult<void>::Failure(count.Error());
	}
	package.dependencies.reserve(count.Value());
	for (uint32_t i = 0; i < count.Value(); ++i)
	{
		auto id = buffer.ReadStringRef();
		auto name = buffer.ReadStringRef();
		if (!id || !name)
		{
			return FailWithPath<void>(!id ? id.Error() : name.Error(), options, 0);
		}
		package.dependencies.push_back({ id.TakeValue(), name.TakeValue() });
	}

	if (package.header.version >= 2)
	{
		auto branchCount = ReadBoundedCount(
			buffer, false, options.limits.maximumBranches, "branch count exceeds the configured limit", options, 0);
		if (!branchCount)
		{
			return TResult<void>::Failure(branchCount.Error());
		}
		auto branches = ReadStringRefs(buffer, branchCount.Value(), options, 0);
		if (!branches)
		{
			return TResult<void>::Failure(branches.Error());
		}
		package.branches = branches.TakeValue();
	}
	return TResult<void>::Success();
}

TResult<void> ParseImageItem(
	CByteBuffer& record,
	FPackageItem& item,
	const FPackageParserOptions& options)
{
	auto scaleOption = record.ReadI8();
	if (!scaleOption)
	{
		return FailWithPath<void>(scaleOption.Error(), options, 1);
	}
	if (scaleOption.Value() == 1)
	{
		auto x = record.ReadI32();
		auto y = record.ReadI32();
		auto width = record.ReadI32();
		auto height = record.ReadI32();
		auto tileIndex = record.ReadI32();
		if (!x || !y || !width || !height || !tileIndex)
		{
			const FFuiError& error = !x ? x.Error() : !y ? y.Error() : !width ? width.Error()
				: !height ? height.Error() : tileIndex.Error();
			return FailWithPath<void>(error, options, 1);
		}
		// The exported grid is expressed in the untrimmed source image space.
		// It may therefore extend past the package item's trimmed dimensions.
		// This is accepted by FairyGUI's official runtimes; only reject values
		// that cannot describe a rectangle at all.
		if (x.Value() < 0 || y.Value() < 0 || width.Value() < 0 || height.Value() < 0)
		{
			return FailWithPath<void>(MakeFuiError(
				EFuiErrorCode::MalformedRecord,
				record.AbsoluteOffset() - sizeof(int32_t) * 5,
				"image scale-9 grid contains a negative value"), options, 1);
		}
		item.hasScale9Grid = true;
		item.scale9Grid = { x.Value(), y.Value(), width.Value(), height.Value() };
		item.tileGridIndex = tileIndex.Value();
	}
	else if (scaleOption.Value() == 2)
	{
		item.scaleByTile = true;
	}
	auto smoothing = record.ReadBool();
	if (!smoothing)
	{
		return FailWithPath<void>(smoothing.Error(), options, 1);
	}
	item.smoothing = smoothing.Value();
	return TResult<void>::Success();
}

TResult<void> ParseItems(
	CByteBuffer& buffer,
	const FFuiBlockIndex& blocks,
	FPackageData& package,
	const FPackageParserOptions& options)
{
	auto positioned = PositionAtBlock(buffer, blocks, 1, true, options);
	if (!positioned)
	{
		return positioned;
	}
	auto count = ReadBoundedCount(
		buffer, false, options.limits.maximumItems, "item count exceeds the configured limit", options, 1);
	if (!count)
	{
		return TResult<void>::Failure(count.Error());
	}
	package.items.reserve(count.Value());

	for (uint32_t itemIndex = 0; itemIndex < count.Value(); ++itemIndex)
	{
		size_t recordEnd = 0;
		auto recordResult = ReadRecord(buffer, true, options, 1, recordEnd);
		if (!recordResult)
		{
			return TResult<void>::Failure(recordResult.Error());
		}
		CByteBuffer record = recordResult.TakeValue();

		auto type = record.ReadU8();
		auto id = record.ReadStringRef();
		auto name = record.ReadStringRef();
		auto skippedPath = record.Skip(2);
		auto file = record.ReadStringRef();
		auto exported = record.ReadBool();
		auto width = record.ReadI32();
		auto height = record.ReadI32();
		if (!type || !id || !name || !skippedPath || !file || !exported || !width || !height)
		{
			const FFuiError& error = !type ? type.Error() : !id ? id.Error() : !name ? name.Error()
				: !skippedPath ? skippedPath.Error() : !file ? file.Error() : !exported ? exported.Error()
				: !width ? width.Error() : height.Error();
			return FailWithPath<void>(error, options, 1);
		}
		if (width.Value() < 0 || height.Value() < 0)
		{
			return FailWithPath<void>(MakeFuiError(
				EFuiErrorCode::MalformedRecord,
				record.AbsoluteOffset() - sizeof(int32_t) * 2,
				"package item dimensions cannot be negative"), options, 1);
		}

		if (type.Value() > static_cast<uint8_t>(EWirePackageItemType::DragonBones))
		{
			return FailWithPath<void>(MakeFuiError(
				EFuiErrorCode::UnsupportedItemType,
				record.View().Offset(),
				"package item type is unknown"), options, 1);
		}

		FPackageItem item;
		item.type = static_cast<EWirePackageItemType>(type.Value());
		item.id = id.TakeValue();
		item.name = name.TakeValue();
		item.file = file.TakeValue();
		item.exported = exported.Value();
		item.width = width.Value();
		item.height = height.Value();

		switch (item.type)
		{
		case EWirePackageItemType::Image:
			item.objectType = EWireObjectType::Image;
			if (auto parsed = ParseImageItem(record, item, options); !parsed)
			{
				return parsed;
			}
			break;
		case EWirePackageItemType::MovieClip:
		{
			item.objectType = EWireObjectType::MovieClip;
			auto smoothing = record.ReadBool();
			auto rawData = record.ReadBufferView();
			if (!smoothing || !rawData)
			{
				return FailWithPath<void>(!smoothing ? smoothing.Error() : rawData.Error(), options, 1);
			}
			item.smoothing = smoothing.Value();
			item.rawData = rawData.TakeValue();
			break;
		}
		case EWirePackageItemType::Font:
		{
			auto rawData = record.ReadBufferView();
			if (!rawData)
			{
				return FailWithPath<void>(rawData.Error(), options, 1);
			}
			item.rawData = rawData.TakeValue();
			break;
		}
		case EWirePackageItemType::Component:
		{
			auto extension = record.ReadU8();
			auto rawData = record.ReadBufferView();
			if (!extension || !rawData)
			{
				return FailWithPath<void>(!extension ? extension.Error() : rawData.Error(), options, 1);
			}
			item.objectType = extension.Value() > 0
				? static_cast<EWireObjectType>(extension.Value())
				: EWireObjectType::Component;
			item.rawData = rawData.TakeValue();
			break;
		}
		case EWirePackageItemType::Spine:
		case EWirePackageItemType::DragonBones:
		{
			auto anchorX = record.ReadF32();
			auto anchorY = record.ReadF32();
			if (!anchorX || !anchorY)
			{
				return FailWithPath<void>(!anchorX ? anchorX.Error() : anchorY.Error(), options, 1);
			}
			item.skeletonAnchorX = anchorX.Value();
			item.skeletonAnchorY = anchorY.Value();
			break;
		}
		default:
			break;
		}

		if (package.header.version >= 2)
		{
			auto branchName = record.ReadStringRef();
			auto branchCount = record.ReadU8();
			if (!branchName || !branchCount)
			{
				return FailWithPath<void>(!branchName ? branchName.Error() : branchCount.Error(), options, 1);
			}
			item.branchName = branchName.TakeValue();
			if (branchCount.Value() > 0)
			{
				const uint32_t refsToRead = package.branches.empty() ? 1U : branchCount.Value();
				auto branches = ReadStringRefs(record, refsToRead, options, 1);
				if (!branches)
				{
					return TResult<void>::Failure(branches.Error());
				}
				item.branches = branches.TakeValue();
			}

			auto highResolutionCount = record.ReadU8();
			if (!highResolutionCount)
			{
				return FailWithPath<void>(highResolutionCount.Error(), options, 1);
			}
			auto highResolution = ReadStringRefs(record, highResolutionCount.Value(), options, 1);
			if (!highResolution)
			{
				return TResult<void>::Failure(highResolution.Error());
			}
			item.highResolution = highResolution.TakeValue();
		}

		if (item.id.empty())
		{
			return FailWithPath<void>(MakeFuiError(
				EFuiErrorCode::MalformedRecord,
				record.View().Offset(),
				"package item has an empty id"), options, 1);
		}
		if (package.itemById.find(item.id) != package.itemById.end())
		{
			FFuiError error = MakeFuiError(EFuiErrorCode::DuplicateId, record.View().Offset(), "duplicate package item id");
			error.itemId = item.id;
			return FailWithPath<void>(std::move(error), options, 1);
		}
		const size_t storedIndex = package.items.size();
		package.itemById[item.id] = storedIndex;
		if (!item.name.empty())
		{
			if (package.itemByName.find(item.name) != package.itemByName.end())
			{
				FFuiError error = MakeFuiError(EFuiErrorCode::DuplicateId, record.View().Offset(), "duplicate package item name");
				error.itemId = item.id;
				return FailWithPath<void>(std::move(error), options, 1);
			}
			package.itemByName[item.name] = storedIndex;
		}
		package.items.push_back(std::move(item));
		auto advanced = buffer.SetPosition(recordEnd);
		if (!advanced)
		{
			return FailWithPath<void>(advanced.Error(), options, 1);
		}
	}
	return TResult<void>::Success();
}

TResult<void> ParseSprites(
	CByteBuffer& buffer,
	const FFuiBlockIndex& blocks,
	FPackageData& package,
	const FPackageParserOptions& options)
{
	if (!blocks.HasBlock(2))
	{
		return TResult<void>::Success();
	}
	auto positioned = PositionAtBlock(buffer, blocks, 2, false, options);
	if (!positioned)
	{
		return positioned;
	}
	auto count = ReadBoundedCount(
		buffer, false, options.limits.maximumSprites, "sprite count exceeds the configured limit", options, 2);
	if (!count)
	{
		return TResult<void>::Failure(count.Error());
	}
	package.sprites.reserve(count.Value());
	std::unordered_set<std::string> spriteIds;
	for (uint32_t spriteIndex = 0; spriteIndex < count.Value(); ++spriteIndex)
	{
		size_t recordEnd = 0;
		auto recordResult = ReadRecord(buffer, false, options, 2, recordEnd);
		if (!recordResult)
		{
			return TResult<void>::Failure(recordResult.Error());
		}
		CByteBuffer record = recordResult.TakeValue();
		auto itemId = record.ReadStringRef();
		auto atlasId = record.ReadStringRef();
		auto x = record.ReadI32();
		auto y = record.ReadI32();
		auto width = record.ReadI32();
		auto height = record.ReadI32();
		auto rotated = record.ReadBool();
		if (!itemId || !atlasId || !x || !y || !width || !height || !rotated)
		{
			const FFuiError& error = !itemId ? itemId.Error() : !atlasId ? atlasId.Error() : !x ? x.Error()
				: !y ? y.Error() : !width ? width.Error() : !height ? height.Error() : rotated.Error();
			return FailWithPath<void>(error, options, 2);
		}
		if (itemId.Value().empty() || atlasId.Value().empty() || x.Value() < 0 || y.Value() < 0
			|| width.Value() < 0 || height.Value() < 0)
		{
			return FailWithPath<void>(MakeFuiError(
				EFuiErrorCode::MalformedRecord,
				record.View().Offset(),
				"sprite identifiers and rectangle are invalid"), options, 2);
		}

		FAtlasSprite sprite;
		sprite.itemId = itemId.TakeValue();
		sprite.atlasId = atlasId.TakeValue();
		sprite.rect = { x.Value(), y.Value(), width.Value(), height.Value() };
		sprite.rotated = rotated.Value();
		if (package.header.version >= 2)
		{
			auto trimmed = record.ReadBool();
			if (!trimmed)
			{
				return FailWithPath<void>(trimmed.Error(), options, 2);
			}
			if (trimmed.Value())
			{
				auto offsetX = record.ReadI32();
				auto offsetY = record.ReadI32();
				auto originalWidth = record.ReadI32();
				auto originalHeight = record.ReadI32();
				if (!offsetX || !offsetY || !originalWidth || !originalHeight)
				{
					const FFuiError& error = !offsetX ? offsetX.Error() : !offsetY ? offsetY.Error()
						: !originalWidth ? originalWidth.Error() : originalHeight.Error();
					return FailWithPath<void>(error, options, 2);
				}
				if (originalWidth.Value() <= 0 || originalHeight.Value() <= 0)
				{
					return FailWithPath<void>(MakeFuiError(
						EFuiErrorCode::MalformedRecord,
						record.AbsoluteOffset() - sizeof(int32_t) * 2,
						"trimmed sprite original size is invalid"), options, 2);
				}
				sprite.offset = { offsetX.Value(), offsetY.Value() };
				sprite.originalSize = { originalWidth.Value(), originalHeight.Value() };
			}
			else
			{
				sprite.originalSize = { sprite.rect.width, sprite.rect.height };
			}
		}
		else
		{
			sprite.originalSize = { sprite.rect.width, sprite.rect.height };
		}

		const FPackageItem* pAtlas = package.FindItemById(sprite.atlasId);
		if (pAtlas == nullptr || pAtlas->type != EWirePackageItemType::Atlas)
		{
			FFuiError error = MakeFuiError(EFuiErrorCode::MissingReference, record.View().Offset(), "sprite references a missing atlas");
			error.itemId = sprite.itemId;
			return FailWithPath<void>(std::move(error), options, 2);
		}
		// Sprite keys are not restricted to top-level image package items.
		// Movie clips and other exported data may use internal sprite ids, and
		// trimmed/rotated sprites may use source-space rectangles larger than
		// the declared atlas item.  The official runtime only requires a valid
		// atlas reference and resolves the sprite key later.
		if (!spriteIds.insert(sprite.itemId).second)
		{
			FFuiError error = MakeFuiError(EFuiErrorCode::DuplicateId, record.View().Offset(), "duplicate sprite item id");
			error.itemId = sprite.itemId;
			return FailWithPath<void>(std::move(error), options, 2);
		}
		package.sprites.push_back(std::move(sprite));
		auto advanced = buffer.SetPosition(recordEnd);
		if (!advanced)
		{
			return FailWithPath<void>(advanced.Error(), options, 2);
		}
	}
	return TResult<void>::Success();
}

TResult<void> ParseHitTests(
	CByteBuffer& buffer,
	const FFuiBlockIndex& blocks,
	FPackageData& package,
	const FPackageParserOptions& options)
{
	if (!blocks.HasBlock(3))
	{
		return TResult<void>::Success();
	}
	auto positioned = PositionAtBlock(buffer, blocks, 3, false, options);
	if (!positioned)
	{
		return positioned;
	}
	auto count = ReadBoundedCount(
		buffer, false, options.limits.maximumItems, "hit-test count exceeds the configured limit", options, 3);
	if (!count)
	{
		return TResult<void>::Failure(count.Error());
	}
	for (uint32_t hitIndex = 0; hitIndex < count.Value(); ++hitIndex)
	{
		size_t recordEnd = 0;
		auto recordResult = ReadRecord(buffer, true, options, 3, recordEnd);
		if (!recordResult)
		{
			return TResult<void>::Failure(recordResult.Error());
		}
		CByteBuffer record = recordResult.TakeValue();
		auto itemId = record.ReadStringRef();
		if (!itemId)
		{
			return FailWithPath<void>(itemId.Error(), options, 3);
		}
		const auto itemIt = package.itemById.find(itemId.Value());
		if (itemIt == package.itemById.end())
		{
			FFuiError error = MakeFuiError(EFuiErrorCode::MissingReference, record.View().Offset(), "hit-test data references a missing item");
			error.itemId = itemId.Value();
			return FailWithPath<void>(std::move(error), options, 3);
		}
		if (package.items[itemIt->second].type != EWirePackageItemType::Image)
		{
			return FailWithPath<void>(MakeFuiError(
				EFuiErrorCode::MalformedRecord,
				record.View().Offset(),
				"hit-test data is attached to a non-image item"), options, 3);
		}
		auto data = record.ReadView(record.Remaining());
		if (!data)
		{
			return FailWithPath<void>(data.Error(), options, 3);
		}
		package.items[itemIt->second].hitTestData = data.TakeValue();
		auto advanced = buffer.SetPosition(recordEnd);
		if (!advanced)
		{
			return FailWithPath<void>(advanced.Error(), options, 3);
		}
	}
	return TResult<void>::Success();
}
}

TResult<FPackageData> CPackageParser::Parse(
	const FOwnedBuffer& buffer,
	const FPackageParserOptions& options)
{
	return Parse(buffer.View(), options);
}

TResult<FPackageData> CPackageParser::Parse(
	FBufferView view,
	const FPackageParserOptions& options)
{
	if (!view.IsValid() || view.Size() > options.limits.maximumFileBytes)
	{
		return FailWithPath<FPackageData>(MakeFuiError(
			EFuiErrorCode::InvalidLength,
			view.Offset(),
			"package file is invalid or exceeds the configured size limit"), options);
	}

	CByteBuffer buffer(view, options.utf8Policy, options.pWarnings);
	auto magic = buffer.ReadU32();
	if (!magic)
	{
		return FailWithPath<FPackageData>(magic.Error(), options);
	}
	if (magic.Value() != kFuiMagic)
	{
		return FailWithPath<FPackageData>(MakeFuiError(
			EFuiErrorCode::InvalidMagic,
			view.Offset(),
			"input is not a FairyGUI binary package"), options);
	}

	FPackageData package;
	package.source = view;
	auto version = buffer.ReadI32();
	auto compressed = buffer.ReadBool();
	auto packageId = buffer.ReadUtf8();
	auto packageName = buffer.ReadUtf8();
	if (!version || !compressed || !packageId || !packageName)
	{
		const FFuiError& error = !version ? version.Error() : !compressed ? compressed.Error()
			: !packageId ? packageId.Error() : packageName.Error();
		return FailWithPath<FPackageData>(error, options);
	}
	if (version.Value() < kMinimumFuiVersion || version.Value() > kMaximumFuiVersion)
	{
		return FailWithPath<FPackageData>(MakeFuiError(
			EFuiErrorCode::UnsupportedVersion,
			view.Offset() + sizeof(uint32_t),
			"FairyGUI package version is not supported"), options);
	}
	if (compressed.Value())
	{
		return FailWithPath<FPackageData>(MakeFuiError(
			EFuiErrorCode::UnsupportedCompression,
			buffer.AbsoluteOffset(),
			"compressed FairyGUI packages are not enabled"), options);
	}
	if (packageId.Value().empty())
	{
		return FailWithPath<FPackageData>(MakeFuiError(
			EFuiErrorCode::MalformedRecord,
			view.Offset() + sizeof(uint32_t) + sizeof(int32_t) + sizeof(uint8_t),
			"FairyGUI package id cannot be empty"), options);
	}
	package.header.version = version.Value();
	package.header.compressed = compressed.Value();
	package.header.id = packageId.TakeValue();
	package.header.name = packageName.TakeValue();
	buffer.SetVersion(package.header.version);

	auto skippedReserved = buffer.Skip(20);
	if (!skippedReserved)
	{
		return FailWithPath<FPackageData>(skippedReserved.Error(), options);
	}
	const size_t indexOffset = buffer.Position();
	auto blockIndex = FFuiBlockIndex::Read(buffer, indexOffset);
	if (!blockIndex)
	{
		return FailWithPath<FPackageData>(blockIndex.Error(), options);
	}

	auto strings = ParseStringTable(buffer, blockIndex.Value(), package, options);
	if (!strings)
	{
		return TResult<FPackageData>::Failure(strings.Error());
	}
	buffer.SetStringTable(&package.stringTable);
	auto dependencies = ParseDependencies(buffer, blockIndex.Value(), package, options);
	if (!dependencies)
	{
		return TResult<FPackageData>::Failure(dependencies.Error());
	}
	auto items = ParseItems(buffer, blockIndex.Value(), package, options);
	if (!items)
	{
		return TResult<FPackageData>::Failure(items.Error());
	}
	auto sprites = ParseSprites(buffer, blockIndex.Value(), package, options);
	if (!sprites)
	{
		return TResult<FPackageData>::Failure(sprites.Error());
	}
	auto hitTests = ParseHitTests(buffer, blockIndex.Value(), package, options);
	if (!hitTests)
	{
		return TResult<FPackageData>::Failure(hitTests.Error());
	}
	return TResult<FPackageData>::Success(std::move(package));
}
}
