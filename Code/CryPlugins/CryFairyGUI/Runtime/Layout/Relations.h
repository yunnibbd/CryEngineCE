#pragma once

#include "../../Format/OwnedBuffer.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"
#include "../../Interface/FairyGuiHandles.h"
#include "../Foundation/UIMath.h"

#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
class CGObject;

enum class ERelationType : uint8_t
{
	LeftLeft,
	LeftCenter,
	LeftRight,
	CenterCenter,
	RightLeft,
	RightCenter,
	RightRight,
	TopTop,
	TopMiddle,
	TopBottom,
	MiddleMiddle,
	BottomTop,
	BottomMiddle,
	BottomBottom,
	Width,
	Height,
	LeftExtLeft,
	LeftExtRight,
	RightExtLeft,
	RightExtRight,
	TopExtTop,
	TopExtBottom,
	BottomExtTop,
	BottomExtBottom,
	Size
};

class CRelations
{
public:
	explicit CRelations(CGObject& owner);

	Format::TResult<void> Setup(const Format::FBufferView& data,
		const Format::FPackageData& packageData, bool indexedObjectData, bool parentToChild);
	bool Add(CGObject& target, ERelationType type, bool percent = false);
	bool Remove(CGObject& target, ERelationType type);
	bool Contains(const CGObject& target) const;
	void TargetHandles(std::vector<SFairyGuiObjectHandle>& output) const;
	void TargetHandlesForAxis(bool horizontal, std::vector<SFairyGuiObjectHandle>& output) const;
	bool Apply();
	void Clear();
	bool Empty() const { return m_items.empty(); }

private:
	struct FDefinition
	{
		ERelationType type = ERelationType::LeftLeft;
		bool percent = false;
	};

	struct FItem
	{
		SFairyGuiObjectHandle target;
		std::vector<FDefinition> definitions;
		FVec2 targetPosition;
		FVec2 targetSize;
	};

	bool ApplyItem(FItem& item, CGObject& target);
	bool ApplyOwnerSizeChange(const FVec2& oldSize, const FVec2& newSize);
	CGObject* ResolveTarget(int16_t targetIndex, bool parentToChild) const;

	CGObject& m_owner;
	std::vector<FItem> m_items;
	FVec2 m_ownerPosition;
	FVec2 m_ownerSize;
	bool m_applying = false;
};
}
