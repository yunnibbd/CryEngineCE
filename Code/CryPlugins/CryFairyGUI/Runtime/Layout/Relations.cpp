#include "Relations.h"

#include "../Controls/GComponent.h"
#include "../Foundation/UIContext.h"
#include "../../Format/ByteBuffer.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
bool Different(float lhs, float rhs)
{
	return std::fabs(lhs - rhs) > 0.0001f;
}

bool IsHorizontalPosition(ERelationType type)
{
	return type <= ERelationType::RightRight;
}

bool IsVerticalPosition(ERelationType type)
{
	return type >= ERelationType::TopTop && type <= ERelationType::BottomBottom;
}

bool IsHorizontalRelation(ERelationType type)
{
	return IsHorizontalPosition(type)
		|| type == ERelationType::Width
		|| (type >= ERelationType::LeftExtLeft && type <= ERelationType::RightExtRight);
}

bool IsVerticalRelation(ERelationType type)
{
	return IsVerticalPosition(type)
		|| type == ERelationType::Height
		|| (type >= ERelationType::TopExtTop && type <= ERelationType::BottomExtBottom);
}

}

CRelations::CRelations(CGObject& owner)
	: m_owner(owner)
	, m_ownerPosition(owner.Position())
	, m_ownerSize(owner.Size())
{
}

bool CRelations::Add(CGObject& target, ERelationType type, bool percent)
{
	if (&target == &m_owner || type > ERelationType::Size)
	{
		return false;
	}
	FItem* pItem = nullptr;
	for (FItem& item : m_items)
	{
		if (item.target == target.GetHandle())
		{
			pItem = &item;
			break;
		}
	}
	if (pItem == nullptr)
	{
		FItem item;
		item.target = target.GetHandle();
		item.targetPosition = target.Position();
		item.targetSize = target.Size();
		m_items.push_back(std::move(item));
		pItem = &m_items.back();
	}
	auto addDefinition = [&](ERelationType definitionType)
	{
		const auto duplicate = std::find_if(pItem->definitions.begin(), pItem->definitions.end(),
			[definitionType](const FDefinition& definition) { return definition.type == definitionType; });
		if (duplicate == pItem->definitions.end())
		{
			pItem->definitions.push_back({ definitionType, percent });
		}
	};
	if (type == ERelationType::Size)
	{
		addDefinition(ERelationType::Width);
		addDefinition(ERelationType::Height);
	}
	else
	{
		addDefinition(type);
	}
	m_ownerPosition = m_owner.Position();
	m_ownerSize = m_owner.Size();
	return true;
}

bool CRelations::Remove(CGObject& target, ERelationType type)
{
	for (auto item = m_items.begin(); item != m_items.end(); ++item)
	{
		if (item->target != target.GetHandle())
		{
			continue;
		}
		const auto shouldRemove = [type](const FDefinition& definition)
		{
			return definition.type == type || (type == ERelationType::Size
				&& (definition.type == ERelationType::Width || definition.type == ERelationType::Height));
		};
		const size_t oldCount = item->definitions.size();
		item->definitions.erase(std::remove_if(item->definitions.begin(), item->definitions.end(), shouldRemove),
			item->definitions.end());
		const bool removed = oldCount != item->definitions.size();
		if (item->definitions.empty())
		{
			m_items.erase(item);
		}
		return removed;
	}
	return false;
}

bool CRelations::Contains(const CGObject& target) const
{
	return std::any_of(m_items.begin(), m_items.end(), [&](const FItem& item)
	{
		return item.target == target.GetHandle();
	});
}

void CRelations::TargetHandles(std::vector<SFairyGuiObjectHandle>& output) const
{
	for (const FItem& item : m_items)
	{
		output.push_back(item.target);
	}
}

void CRelations::TargetHandlesForAxis(bool horizontal, std::vector<SFairyGuiObjectHandle>& output) const
{
	for (const FItem& item : m_items)
	{
		const bool dependsOnAxis = std::any_of(item.definitions.begin(), item.definitions.end(),
			[horizontal](const FDefinition& definition)
			{
				return horizontal ? IsHorizontalRelation(definition.type) : IsVerticalRelation(definition.type);
			});
		if (dependsOnAxis)
		{
			output.push_back(item.target);
		}
	}
}

CGObject* CRelations::ResolveTarget(int16_t targetIndex, bool parentToChild) const
{
	CGComponent* pParent = m_owner.Parent();
	if (targetIndex == -1)
	{
		return pParent;
	}
	if (parentToChild)
	{
		const auto* pComponent = dynamic_cast<const CGComponent*>(&m_owner);
		return pComponent != nullptr ? pComponent->ChildAt(static_cast<size_t>(targetIndex)) : nullptr;
	}
	return pParent != nullptr ? pParent->ChildAt(static_cast<size_t>(targetIndex)) : nullptr;
}

Format::TResult<void> CRelations::Setup(const Format::FBufferView& data,
	const Format::FPackageData& packageData, bool indexedObjectData, bool parentToChild)
{
	Clear();
	m_ownerPosition = m_owner.Position();
	m_ownerSize = m_owner.Size();
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	if (indexedObjectData)
	{
		auto block = buffer.SeekBlock(0, 3);
		if (!block)
		{
			return Format::TResult<void>::Failure(block.Error());
		}
		if (!block.Value())
		{
			return Format::TResult<void>::Success();
		}
	}
	auto count = buffer.ReadU8();
	if (!count)
	{
		return Format::TResult<void>::Failure(count.Error());
	}
	for (uint32_t index = 0; index < count.Value(); ++index)
	{
		auto targetIndex = buffer.ReadI16();
		auto definitionCount = buffer.ReadU8();
		if (!targetIndex || !definitionCount)
		{
			return Format::TResult<void>::Failure(!targetIndex ? targetIndex.Error() : definitionCount.Error());
		}
		CGObject* pTarget = ResolveTarget(targetIndex.Value(), parentToChild);
		if (pTarget == nullptr)
		{
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MissingReference, buffer.AbsoluteOffset(), "relation target is invalid"));
		}
		FItem item;
		item.target = pTarget->GetHandle();
		item.targetPosition = pTarget->Position();
		item.targetSize = pTarget->Size();
		item.definitions.reserve(definitionCount.Value());
		for (uint32_t definition = 0; definition < definitionCount.Value(); ++definition)
		{
			auto type = buffer.ReadU8();
			auto percent = buffer.ReadBool();
			if (!type || !percent || type.Value() > static_cast<uint8_t>(ERelationType::Size))
			{
				return Format::TResult<void>::Failure(!type ? type.Error() : !percent ? percent.Error()
					: Format::MakeFuiError(Format::EFuiErrorCode::MalformedRecord,
						buffer.AbsoluteOffset() - 2, "relation type is invalid"));
			}
			const ERelationType relationType = static_cast<ERelationType>(type.Value());
			if (relationType == ERelationType::Size)
			{
				item.definitions.push_back({ ERelationType::Width, percent.Value() });
				item.definitions.push_back({ ERelationType::Height, percent.Value() });
			}
			else
			{
				item.definitions.push_back({ relationType, percent.Value() });
			}
		}
		m_items.push_back(std::move(item));
	}
	return Format::TResult<void>::Success();
}

bool CRelations::ApplyItem(FItem& item, CGObject& target)
{
	const FVec2 oldOwnerPosition = m_owner.Position();
	const FVec2 oldOwnerSize = m_owner.Size();
	FVec2 position = oldOwnerPosition;
	FVec2 size = oldOwnerSize;
	const FVec2 ownerPivot = m_owner.Pivot();
	const bool ownerPivotAsAnchor = m_owner.PivotAsAnchor();
	const FVec2 targetPosition = target.Position();
	const FVec2 targetSize = target.Size();
	const bool targetIsParent = &target == m_owner.Parent();
	// Children already inherit their parent's display transform. Applying the
	// parent's stage movement again to a child relation would double that
	// movement in the child's local coordinates.
	const float dx = targetIsParent ? 0.0f : targetPosition.x - item.targetPosition.x;
	const float dy = targetIsParent ? 0.0f : targetPosition.y - item.targetPosition.y;
	const float dw = targetSize.x - item.targetSize.x;
	const float dh = targetSize.y - item.targetSize.y;
	const float targetPositionX = targetIsParent ? 0.0f : targetPosition.x;
	const float targetPositionY = targetIsParent ? 0.0f : targetPosition.y;
	const float targetPivotX = !targetIsParent && target.PivotAsAnchor() ? target.Pivot().x : 0.0f;
	const float targetPivotY = !targetIsParent && target.PivotAsAnchor() ? target.Pivot().y : 0.0f;

	auto xMin = [&]() { return ownerPivotAsAnchor ? position.x - size.x * ownerPivot.x : position.x; };
	auto yMin = [&]() { return ownerPivotAsAnchor ? position.y - size.y * ownerPivot.y : position.y; };
	auto setXMin = [&](float value)
	{
		position.x = ownerPivotAsAnchor ? value + size.x * ownerPivot.x : value;
	};
	auto setYMin = [&](float value)
	{
		position.y = ownerPivotAsAnchor ? value + size.y * ownerPivot.y : value;
	};
	auto setWidth = [&](float value)
	{
		value = std::max(0.0f, value);
		if (!ownerPivotAsAnchor) position.x -= ownerPivot.x * (value - size.x);
		size.x = value;
	};
	auto setHeight = [&](float value)
	{
		value = std::max(0.0f, value);
		if (!ownerPivotAsAnchor) position.y -= ownerPivot.y * (value - size.y);
		size.y = value;
	};

	for (const FDefinition& definition : item.definitions)
	{
		// Target position changes are independent from target size changes in
		// upstream FairyGUI.  Keeping the two phases explicit also merges a
		// position+size update into one final owner write.
		if (IsHorizontalPosition(definition.type))
		{
			position.x += dx;
		}
		else if (IsVerticalPosition(definition.type))
		{
			position.y += dy;
		}
		else if (definition.type == ERelationType::LeftExtLeft || definition.type == ERelationType::LeftExtRight)
		{
			const float minimum = xMin();
			setWidth(size.x - dx);
			setXMin(targetIsParent ? minimum : minimum + dx);
		}
		else if (definition.type == ERelationType::RightExtLeft || definition.type == ERelationType::RightExtRight)
		{
			const float minimum = xMin();
			setWidth(size.x + dx);
			if (!targetIsParent) setXMin(minimum);
		}
		else if (definition.type == ERelationType::TopExtTop || definition.type == ERelationType::TopExtBottom)
		{
			const float minimum = yMin();
			setHeight(size.y - dy);
			setYMin(targetIsParent ? minimum : minimum + dy);
		}
		else if (definition.type == ERelationType::BottomExtTop || definition.type == ERelationType::BottomExtBottom)
		{
			const float minimum = yMin();
			setHeight(size.y + dy);
			if (!targetIsParent) setYMin(minimum);
		}

		if (dw != 0.0f && (IsHorizontalPosition(definition.type)
			|| definition.type == ERelationType::Width
			|| (definition.type >= ERelationType::LeftExtLeft && definition.type <= ERelationType::RightExtRight)))
		{
			const float delta = definition.percent && item.targetSize.x != 0.0f
				? targetSize.x / item.targetSize.x : dw;
			float value = 0.0f;
			const float minimum = xMin();
			switch (definition.type)
			{
			case ERelationType::LeftLeft:
				if (definition.percent) setXMin(targetPositionX + (minimum - targetPositionX) * delta);
				else position.x += delta * -targetPivotX;
				break;
			case ERelationType::LeftCenter:
				if (definition.percent) setXMin(targetPositionX + (minimum - targetPositionX) * delta);
				else position.x += delta * (0.5f - targetPivotX);
				break;
			case ERelationType::LeftRight:
				if (definition.percent) setXMin(targetPositionX + (minimum - targetPositionX) * delta);
				else position.x += delta * (1.0f - targetPivotX);
				break;
			case ERelationType::CenterCenter:
				if (definition.percent) setXMin(targetPositionX + (minimum + size.x * 0.5f - targetPositionX) * delta - size.x * 0.5f);
				else position.x += delta * (0.5f - targetPivotX);
				break;
			case ERelationType::RightLeft:
				if (definition.percent) setXMin(targetPositionX + (minimum + size.x - targetPositionX) * delta - size.x);
				else position.x += delta * -targetPivotX;
				break;
			case ERelationType::RightCenter:
				if (definition.percent) setXMin(targetPositionX + (minimum + size.x - targetPositionX) * delta - size.x);
				else position.x += delta * (0.5f - targetPivotX);
				break;
			case ERelationType::RightRight:
				if (definition.percent) setXMin(targetPositionX + (minimum + size.x - targetPositionX) * delta - size.x);
				else position.x += delta * (1.0f - targetPivotX);
				break;
			case ERelationType::Width:
				value = oldOwnerSize.x - item.targetSize.x;
				if (definition.percent) value *= delta;
				if (targetIsParent && ownerPivotAsAnchor)
				{
					const float preserved = xMin();
					setWidth(targetSize.x + value);
					setXMin(preserved);
				}
				else setWidth(targetSize.x + value);
				break;
			case ERelationType::LeftExtLeft:
			case ERelationType::LeftExtRight:
				value = definition.percent ? targetPositionX + (minimum - targetPositionX) * delta - minimum
					: delta * (definition.type == ERelationType::LeftExtRight ? 1.0f - targetPivotX : -targetPivotX);
				setWidth(size.x - value);
				setXMin(minimum + value);
				break;
			case ERelationType::RightExtLeft:
			case ERelationType::RightExtRight:
				value = definition.percent ? targetPositionX + (minimum + size.x - targetPositionX) * delta - (minimum + size.x)
					: delta * (definition.type == ERelationType::RightExtRight ? 1.0f - targetPivotX : -targetPivotX);
				setWidth(size.x + value);
				setXMin(minimum);
				break;
			default: break;
			}
		}
		if (dh != 0.0f && (IsVerticalPosition(definition.type)
			|| definition.type == ERelationType::Height
			|| (definition.type >= ERelationType::TopExtTop && definition.type <= ERelationType::BottomExtBottom)))
		{
			const float delta = definition.percent && item.targetSize.y != 0.0f
				? targetSize.y / item.targetSize.y : dh;
			float value = 0.0f;
			const float minimum = yMin();
			switch (definition.type)
			{
			case ERelationType::TopTop:
				if (definition.percent) setYMin(targetPositionY + (minimum - targetPositionY) * delta);
				else position.y += delta * -targetPivotY;
				break;
			case ERelationType::TopMiddle:
				if (definition.percent) setYMin(targetPositionY + (minimum - targetPositionY) * delta);
				else position.y += delta * (0.5f - targetPivotY);
				break;
			case ERelationType::TopBottom:
				if (definition.percent) setYMin(targetPositionY + (minimum - targetPositionY) * delta);
				else position.y += delta * (1.0f - targetPivotY);
				break;
			case ERelationType::MiddleMiddle:
				if (definition.percent) setYMin(targetPositionY + (minimum + size.y * 0.5f - targetPositionY) * delta - size.y * 0.5f);
				else position.y += delta * (0.5f - targetPivotY);
				break;
			case ERelationType::BottomTop:
				if (definition.percent) setYMin(targetPositionY + (minimum + size.y - targetPositionY) * delta - size.y);
				else position.y += delta * -targetPivotY;
				break;
			case ERelationType::BottomMiddle:
				if (definition.percent) setYMin(targetPositionY + (minimum + size.y - targetPositionY) * delta - size.y);
				else position.y += delta * (0.5f - targetPivotY);
				break;
			case ERelationType::BottomBottom:
				if (definition.percent) setYMin(targetPositionY + (minimum + size.y - targetPositionY) * delta - size.y);
				else position.y += delta * (1.0f - targetPivotY);
				break;
			case ERelationType::Height:
				value = oldOwnerSize.y - item.targetSize.y;
				if (definition.percent) value *= delta;
				if (targetIsParent && ownerPivotAsAnchor)
				{
					const float preserved = yMin();
					setHeight(targetSize.y + value);
					setYMin(preserved);
				}
				else setHeight(targetSize.y + value);
				break;
			case ERelationType::TopExtTop:
			case ERelationType::TopExtBottom:
				value = definition.percent ? targetPositionY + (minimum - targetPositionY) * delta - minimum
					: delta * (definition.type == ERelationType::TopExtBottom ? 1.0f - targetPivotY : -targetPivotY);
				setHeight(size.y - value);
				setYMin(minimum + value);
				break;
			case ERelationType::BottomExtTop:
			case ERelationType::BottomExtBottom:
				value = definition.percent ? targetPositionY + (minimum + size.y - targetPositionY) * delta - (minimum + size.y)
					: delta * (definition.type == ERelationType::BottomExtBottom ? 1.0f - targetPivotY : -targetPivotY);
				setHeight(size.y + value);
				setYMin(minimum);
				break;
			default: break;
			}
		}
	}

	item.targetPosition = targetPosition;
	item.targetSize = targetSize;
	if (Different(size.x, oldOwnerSize.x) || Different(size.y, oldOwnerSize.y))
	{
		m_owner.SetSize(std::max(0.0f, size.x), std::max(0.0f, size.y));
	}
	if (Different(position.x, oldOwnerPosition.x) || Different(position.y, oldOwnerPosition.y))
	{
		m_owner.SetPosition(position.x, position.y);
	}
	return Different(position.x, oldOwnerPosition.x) || Different(position.y, oldOwnerPosition.y)
		|| Different(size.x, oldOwnerSize.x) || Different(size.y, oldOwnerSize.y);
}

bool CRelations::ApplyOwnerSizeChange(const FVec2& oldSize, const FVec2& newSize)
{
	const float widthDelta = newSize.x - oldSize.x;
	const float heightDelta = newSize.y - oldSize.y;
	if (!Different(widthDelta, 0.0f) && !Different(heightDelta, 0.0f))
	{
		return false;
	}
	FVec2 position = m_owner.Position();
	const FVec2 pivot = m_owner.Pivot();
	for (const FItem& item : m_items)
	{
		for (const FDefinition& definition : item.definitions)
		{
			switch (definition.type)
			{
			case ERelationType::CenterCenter:
				position.x -= (0.5f - pivot.x) * widthDelta;
				break;
			case ERelationType::RightLeft:
			case ERelationType::RightCenter:
			case ERelationType::RightRight:
				position.x -= (1.0f - pivot.x) * widthDelta;
				break;
			case ERelationType::MiddleMiddle:
				position.y -= (0.5f - pivot.y) * heightDelta;
				break;
			case ERelationType::BottomTop:
			case ERelationType::BottomMiddle:
			case ERelationType::BottomBottom:
				position.y -= (1.0f - pivot.y) * heightDelta;
				break;
			default: break;
			}
		}
	}
	if (!Different(position.x, m_owner.Position().x) && !Different(position.y, m_owner.Position().y))
	{
		return false;
	}
	m_owner.SetPosition(position.x, position.y);
	return true;
}

bool CRelations::Apply()
{
	if (m_applying)
	{
		return false;
	}
	m_applying = true;
	bool changed = ApplyOwnerSizeChange(m_ownerSize, m_owner.Size());
	// Establish a fresh baseline after handling a size change made by the
	// caller. ApplyItem can then resize the owner while resolving a target
	// (for example a chat bubble following its text width). In that case the
	// owner's own right/center/bottom relations must preserve its aligned edge
	// in the same pass instead of losing the delta when the baseline is stored.
	m_ownerPosition = m_owner.Position();
	m_ownerSize = m_owner.Size();
	for (FItem& item : m_items)
	{
		if (CGObject* pTarget = m_owner.Context().Objects().ResolveAs<CGObject>(item.target))
		{
			changed |= ApplyItem(item, *pTarget);
		}
	}
	changed |= ApplyOwnerSizeChange(m_ownerSize, m_owner.Size());
	m_ownerPosition = m_owner.Position();
	m_ownerSize = m_owner.Size();
	m_applying = false;
	return changed;
}

void CRelations::Clear()
{
	m_items.clear();
	m_ownerPosition = m_owner.Position();
	m_ownerSize = m_owner.Size();
}
}
