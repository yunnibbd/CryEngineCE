#include "ComponentBlueprintParser.h"

#include "ByteBuffer.h"
#include "FuiBlockIndex.h"

#include <cmath>

namespace Cry::FairyGUI::Format
{
namespace
{
TResult<void> SetBlock(CByteBuffer& buffer, const FFuiBlockIndex& blocks, uint8_t block, bool required)
{
	if (!blocks.HasBlock(block))
	{
		return required
			? TResult<void>::Failure(MakeFuiError(
				EFuiErrorCode::InvalidOffset,
				buffer.View().Offset(),
				"component is missing a required block"))
			: TResult<void>::Success();
	}
	return buffer.SetPosition(blocks.GetBlockOffset(block));
}

TResult<FBufferView> ReadRecord(CByteBuffer& buffer, bool wide)
{
	uint32_t length = 0;
	if (wide)
	{
		auto value = buffer.ReadI32();
		if (!value)
		{
			return TResult<FBufferView>::Failure(value.Error());
		}
		if (value.Value() < 0)
		{
			return TResult<FBufferView>::Failure(MakeFuiError(
				EFuiErrorCode::InvalidLength,
				buffer.AbsoluteOffset() - sizeof(int32_t),
				"component record has a negative length"));
		}
		length = static_cast<uint32_t>(value.Value());
	}
	else
	{
		auto value = buffer.ReadU16();
		if (!value)
		{
			return TResult<FBufferView>::Failure(value.Error());
		}
		length = value.Value();
	}
	return buffer.ReadView(length);
}

TResult<uint32_t> ReadCount16(CByteBuffer& buffer, uint32_t maximum, const char* message)
{
	auto value = buffer.ReadI16();
	if (!value)
	{
		return TResult<uint32_t>::Failure(value.Error());
	}
	if (value.Value() < 0 || static_cast<uint32_t>(value.Value()) > maximum)
	{
		return TResult<uint32_t>::Failure(MakeFuiError(
			EFuiErrorCode::InvalidCount,
			buffer.AbsoluteOffset() - sizeof(int16_t),
			message));
	}
	return TResult<uint32_t>::Success(static_cast<uint32_t>(value.Value()));
}
}

TResult<FComponentBlueprint> CComponentBlueprintParser::Parse(
	const FPackageData& package,
	const FPackageItem& item)
{
	if (item.type != EWirePackageItemType::Component || !item.rawData.IsValid())
	{
		return TResult<FComponentBlueprint>::Failure(MakeFuiError(
			EFuiErrorCode::MalformedRecord,
			item.rawData.Offset(),
			"package item is not a component with raw data"));
	}

	CByteBuffer buffer(item.rawData);
	buffer.SetVersion(package.header.version);
	buffer.SetStringTable(&package.stringTable);
	auto blockIndex = FFuiBlockIndex::Read(buffer, 0);
	if (!blockIndex)
	{
		return TResult<FComponentBlueprint>::Failure(blockIndex.Error());
	}

	FComponentBlueprint blueprint;
	blueprint.packageItemId = item.id;
	auto block = SetBlock(buffer, blockIndex.Value(), 0, true);
	if (!block)
	{
		return TResult<FComponentBlueprint>::Failure(block.Error());
	}
	auto width = buffer.ReadI32();
	auto height = buffer.ReadI32();
	if (!width || !height)
	{
		return TResult<FComponentBlueprint>::Failure(!width ? width.Error() : height.Error());
	}
	if (width.Value() < 0 || height.Value() < 0)
	{
		return TResult<FComponentBlueprint>::Failure(MakeFuiError(
			EFuiErrorCode::MalformedRecord,
			buffer.AbsoluteOffset() - sizeof(int32_t) * 2,
			"component source dimensions cannot be negative"));
	}
	blueprint.sourceWidth = width.Value();
	blueprint.sourceHeight = height.Value();

	auto hasLimits = buffer.ReadBool();
	if (!hasLimits)
	{
		return TResult<FComponentBlueprint>::Failure(hasLimits.Error());
	}
	blueprint.hasSizeLimits = hasLimits.Value();
	if (hasLimits.Value())
	{
		auto minWidth = buffer.ReadI32();
		auto maxWidth = buffer.ReadI32();
		auto minHeight = buffer.ReadI32();
		auto maxHeight = buffer.ReadI32();
		if (!minWidth || !maxWidth || !minHeight || !maxHeight)
		{
			return TResult<FComponentBlueprint>::Failure(!minWidth ? minWidth.Error() : !maxWidth ? maxWidth.Error()
				: !minHeight ? minHeight.Error() : maxHeight.Error());
		}
		if (minWidth.Value() < 0 || maxWidth.Value() < 0
			|| minHeight.Value() < 0 || maxHeight.Value() < 0
			|| (maxWidth.Value() > 0 && maxWidth.Value() < minWidth.Value())
			|| (maxHeight.Value() > 0 && maxHeight.Value() < minHeight.Value()))
		{
			return TResult<FComponentBlueprint>::Failure(MakeFuiError(
				EFuiErrorCode::MalformedRecord,
				buffer.AbsoluteOffset() - sizeof(int32_t) * 4,
				"component size limits are invalid"));
		}
		blueprint.minimumWidth = minWidth.Value();
		blueprint.maximumWidth = maxWidth.Value();
		blueprint.minimumHeight = minHeight.Value();
		blueprint.maximumHeight = maxHeight.Value();
	}

	auto hasPivot = buffer.ReadBool();
	if (!hasPivot)
	{
		return TResult<FComponentBlueprint>::Failure(hasPivot.Error());
	}
	blueprint.hasPivot = hasPivot.Value();
	if (hasPivot.Value())
	{
		auto x = buffer.ReadF32();
		auto y = buffer.ReadF32();
		auto asAnchor = buffer.ReadBool();
		if (!x || !y || !asAnchor)
		{
			return TResult<FComponentBlueprint>::Failure(!x ? x.Error() : !y ? y.Error() : asAnchor.Error());
		}
		blueprint.pivotX = x.Value();
		blueprint.pivotY = y.Value();
		blueprint.pivotAsAnchor = asAnchor.Value();
	}

	auto hasMargin = buffer.ReadBool();
	if (!hasMargin)
	{
		return TResult<FComponentBlueprint>::Failure(hasMargin.Error());
	}
	blueprint.hasMargin = hasMargin.Value();
	if (hasMargin.Value())
	{
		auto top = buffer.ReadI32();
		auto bottom = buffer.ReadI32();
		auto left = buffer.ReadI32();
		auto right = buffer.ReadI32();
		if (!top || !bottom || !left || !right)
		{
			return TResult<FComponentBlueprint>::Failure(!top ? top.Error() : !bottom ? bottom.Error()
				: !left ? left.Error() : right.Error());
		}
		blueprint.marginTop = top.Value();
		blueprint.marginBottom = bottom.Value();
		blueprint.marginLeft = left.Value();
		blueprint.marginRight = right.Value();
	}
	auto overflow = buffer.ReadU8();
	if (!overflow)
	{
		return TResult<FComponentBlueprint>::Failure(overflow.Error());
	}
	if (overflow.Value() > 2)
	{
		return TResult<FComponentBlueprint>::Failure(MakeFuiError(
			EFuiErrorCode::MalformedRecord,
			buffer.AbsoluteOffset() - sizeof(uint8_t),
			"component overflow mode is invalid"));
	}
	blueprint.overflow = overflow.Value();
	auto clipSoftness = buffer.ReadBool();
	if (!clipSoftness)
		return TResult<FComponentBlueprint>::Failure(clipSoftness.Error());
	if (clipSoftness.Value())
	{
		auto softnessX = buffer.ReadF32();
		auto softnessY = buffer.ReadF32();
		if (!softnessX || !softnessY)
			return TResult<FComponentBlueprint>::Failure(!softnessX ? softnessX.Error() : softnessY.Error());
		if (!std::isfinite(softnessX.Value()) || !std::isfinite(softnessY.Value())
			|| softnessX.Value() < 0.0f || softnessY.Value() < 0.0f)
		{
			return TResult<FComponentBlueprint>::Failure(MakeFuiError(
				EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset() - sizeof(float) * 2,
				"component clip softness must be finite and non-negative"));
		}
		blueprint.hasClipSoftness = true;
		blueprint.clipSoftnessX = softnessX.Value();
		blueprint.clipSoftnessY = softnessY.Value();
	}

	if (blockIndex.Value().HasBlock(1))
	{
		block = SetBlock(buffer, blockIndex.Value(), 1, false);
		if (!block)
		{
			return TResult<FComponentBlueprint>::Failure(block.Error());
		}
		auto count = ReadCount16(buffer, 65535, "component controller count is invalid");
		if (!count)
		{
			return TResult<FComponentBlueprint>::Failure(count.Error());
		}
		blueprint.controllers.reserve(count.Value());
		for (uint32_t i = 0; i < count.Value(); ++i)
		{
			auto record = ReadRecord(buffer, false);
			if (!record)
			{
				return TResult<FComponentBlueprint>::Failure(record.Error());
			}
			blueprint.controllers.push_back(record.TakeValue());
		}
	}

	if (blockIndex.Value().HasBlock(2))
	{
		block = SetBlock(buffer, blockIndex.Value(), 2, false);
		if (!block)
		{
			return TResult<FComponentBlueprint>::Failure(block.Error());
		}
		auto count = ReadCount16(buffer, 65535, "component child count is invalid");
		if (!count)
		{
			return TResult<FComponentBlueprint>::Failure(count.Error());
		}
		blueprint.children.reserve(count.Value());
		for (uint32_t i = 0; i < count.Value(); ++i)
		{
			auto recordView = ReadRecord(buffer, false);
			if (!recordView)
			{
				return TResult<FComponentBlueprint>::Failure(recordView.Error());
			}
			CByteBuffer record(recordView.Value());
			record.SetVersion(package.header.version);
			record.SetStringTable(&package.stringTable);
			auto childBlocks = FFuiBlockIndex::Read(record, 0);
			if (!childBlocks)
			{
				return TResult<FComponentBlueprint>::Failure(childBlocks.Error());
			}
			auto childBlock = SetBlock(record, childBlocks.Value(), 0, true);
			if (!childBlock)
			{
				return TResult<FComponentBlueprint>::Failure(childBlock.Error());
			}
			auto objectType = record.ReadU8();
			auto sourceId = record.ReadStringRef();
			auto packageId = record.ReadStringRef();
			if (!objectType || !sourceId || !packageId)
			{
				return TResult<FComponentBlueprint>::Failure(!objectType ? objectType.Error()
					: !sourceId ? sourceId.Error() : packageId.Error());
			}
			FChildBlueprint child;
			child.objectType = objectType.Value();
			child.sourceId = sourceId.TakeValue();
			child.packageId = packageId.TakeValue();
			child.setupData = recordView.TakeValue();
			blueprint.children.push_back(std::move(child));
		}
	}

	if (blockIndex.Value().HasBlock(3))
	{
		const size_t start = blockIndex.Value().GetBlockOffset(3);
		auto view = item.rawData.SubView(start, item.rawData.Size() - start);
		if (!view)
		{
			return TResult<FComponentBlueprint>::Failure(view.Error());
		}
		blueprint.relationData = view.TakeValue();
	}
	if (blockIndex.Value().HasBlock(4))
	{
		const size_t start = blockIndex.Value().GetBlockOffset(4);
		auto view = item.rawData.SubView(start, item.rawData.Size() - start);
		if (!view)
		{
			return TResult<FComponentBlueprint>::Failure(view.Error());
		}
		blueprint.componentData = view.TakeValue();
		block = SetBlock(buffer, blockIndex.Value(), 4, false);
		if (!block) return TResult<FComponentBlueprint>::Failure(block.Error());
		auto customData = buffer.ReadStringRef();
		auto opaque = buffer.ReadBool();
		auto maskChildIndex = buffer.ReadI16();
		if (!customData || !opaque || !maskChildIndex)
		{
			return TResult<FComponentBlueprint>::Failure(!customData ? customData.Error()
				: !opaque ? opaque.Error() : maskChildIndex.Error());
		}
		blueprint.opaque = opaque.Value();
		blueprint.maskChildIndex = maskChildIndex.Value();
		if (blueprint.maskChildIndex >= 0)
		{
			auto inverted = buffer.ReadBool();
			if (!inverted) return TResult<FComponentBlueprint>::Failure(inverted.Error());
			blueprint.maskInverted = inverted.Value();
		}
		auto hitTestId = buffer.ReadStringRef();
		auto hitTestOffsetX = buffer.ReadI32();
		auto hitTestOffsetY = buffer.ReadI32();
		if (!hitTestId || !hitTestOffsetX || !hitTestOffsetY)
			return TResult<FComponentBlueprint>::Failure(!hitTestId ? hitTestId.Error()
				: !hitTestOffsetX ? hitTestOffsetX.Error() : hitTestOffsetY.Error());
		blueprint.pixelHitTestId = hitTestId.TakeValue();
		blueprint.pixelHitTestOffsetX = hitTestOffsetX.Value();
		blueprint.pixelHitTestOffsetY = hitTestOffsetY.Value();
		if (blueprint.pixelHitTestId.empty()
			&& hitTestOffsetX.Value() != 0 && hitTestOffsetY.Value() != -1)
		{
			if (hitTestOffsetY.Value() < 0
				|| static_cast<size_t>(hitTestOffsetY.Value()) >= blueprint.children.size())
			{
				return TResult<FComponentBlueprint>::Failure(MakeFuiError(
					EFuiErrorCode::MissingReference, buffer.AbsoluteOffset(),
					"component shape hit-test child index is invalid"));
			}
			blueprint.shapeHitTestChildIndex = hitTestOffsetY.Value();
		}
	}
	if (blockIndex.Value().HasBlock(5))
	{
		block = SetBlock(buffer, blockIndex.Value(), 5, false);
		if (!block)
		{
			return TResult<FComponentBlueprint>::Failure(block.Error());
		}
		auto count = ReadCount16(buffer, 65535, "component transition count is invalid");
		if (!count)
		{
			return TResult<FComponentBlueprint>::Failure(count.Error());
		}
		blueprint.transitions.reserve(count.Value());
		for (uint32_t i = 0; i < count.Value(); ++i)
		{
			auto record = ReadRecord(buffer, false);
			if (!record)
			{
				return TResult<FComponentBlueprint>::Failure(record.Error());
			}
			blueprint.transitions.push_back(record.TakeValue());
		}
	}
	if (blockIndex.Value().HasBlock(6))
	{
		const size_t start = blockIndex.Value().GetBlockOffset(6);
		auto view = item.rawData.SubView(start, item.rawData.Size() - start);
		if (!view) return TResult<FComponentBlueprint>::Failure(view.Error());
		blueprint.extensionData = view.TakeValue();
	}
	if (blockIndex.Value().HasBlock(7))
	{
		const size_t start = blockIndex.Value().GetBlockOffset(7);
		auto view = item.rawData.SubView(start, item.rawData.Size() - start);
		if (!view) return TResult<FComponentBlueprint>::Failure(view.Error());
		blueprint.scrollData = view.TakeValue();
	}

	return TResult<FComponentBlueprint>::Success(std::move(blueprint));
}
}
