#include "GGraph.h"

#include "../../Format/ByteBuffer.h"

#include <array>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeGraphColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f, ((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f, (color & 0xffu) / 255.0f };
}
}

CGGraph::CGGraph(CUIContext& context)
	: CGObject(context, EObjectType::Graph, std::make_shared<CShapeNode>())
{
}

Format::TResult<void> CGGraph::SetupGraph(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 5);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto type = buffer.ReadU8();
	if (!type || type.Value() > 4)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "graph type is invalid"));
	if (type.Value() == 0) return Format::TResult<void>::Success();
	auto lineSize = buffer.ReadI32();
	auto lineColor = buffer.ReadU32();
	auto fillColor = buffer.ReadU32();
	auto hasCorners = buffer.ReadBool();
	if (!lineSize || !lineColor || !fillColor || !hasCorners)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "graph style is truncated"));
	std::array<float, 4> cornerRadii = {};
	if (hasCorners.Value())
	{
		for (float& radius : cornerRadii)
		{
			auto value = buffer.ReadF32();
			if (!value)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "graph corners are truncated"));
			if (!std::isfinite(value.Value()) || value.Value() < 0.0f)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "graph corner radius is invalid"));
			radius = value.Value();
		}
	}
	ShapeNode()->SetShape(type.Value(), static_cast<float>(lineSize.Value()),
		DecodeGraphColor(lineColor.Value()), DecodeGraphColor(fillColor.Value()));
	if (hasCorners.Value())
	{
		if (type.Value() != 1 || !ShapeNode()->SetRoundedRectangle(cornerRadii))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "graph corner radii require a rectangle"));
	}
	if (type.Value() == 3)
	{
		auto coordinateCount = buffer.ReadI16();
		if (!coordinateCount || coordinateCount.Value() < 6 || coordinateCount.Value() > 8192
			|| coordinateCount.Value() % 2 != 0)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset(), "graph polygon points are invalid"));
		std::vector<FVec2> points;
		points.reserve(static_cast<size_t>(coordinateCount.Value() / 2));
		for (int32_t index = 0; index < coordinateCount.Value() / 2; ++index)
		{
			auto x = buffer.ReadF32();
			auto y = buffer.ReadF32();
			if (!x || !y)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "graph polygon points are truncated"));
			points.push_back({ x.Value(), y.Value() });
		}
		if (!ShapeNode()->SetPolygon(std::move(points)))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "graph polygon cannot be triangulated"));
	}
	else if (type.Value() == 4)
	{
		auto sides = buffer.ReadI16(); auto angle = buffer.ReadF32(); auto count = buffer.ReadI16();
		if (!sides || !angle || !count || sides.Value() < 3 || sides.Value() > 4096
			|| count.Value() < 0 || count.Value() > sides.Value())
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset(), "graph regular polygon is invalid"));
		std::vector<float> distances;
		distances.reserve(static_cast<size_t>(count.Value()));
		for (int32_t index = 0; index < count.Value(); ++index)
		{
			auto distance = buffer.ReadF32();
			if (!distance)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "graph regular polygon distances are truncated"));
			distances.push_back(distance.Value());
		}
		if (!ShapeNode()->SetRegularPolygon(static_cast<uint16_t>(sides.Value()),
			angle.Value(), std::move(distances)))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "graph regular polygon cannot be created"));
	}
	return Format::TResult<void>::Success();
}
}
