#include "GGroup.h"

#include "GComponent.h"
#include "../../Format/ByteBuffer.h"

#include <algorithm>
#include <cfloat>

namespace Cry::FairyGUI
{
CGGroup::CGGroup(CUIContext& context)
	: CGObject(context, EObjectType::Group, std::make_shared<CDisplayObject>())
{
	SetTouchable(false);
}

Format::TResult<void> CGGroup::SetupGroup(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 5);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto layout = buffer.ReadU8();
	auto lineGap = buffer.ReadI32();
	auto columnGap = buffer.ReadI32();
	if (!layout || layout.Value() > 2 || !lineGap || !columnGap)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "group setup is invalid"));
	m_layout = layout.Value();
	m_lineGap = lineGap.Value();
	m_columnGap = columnGap.Value();
	if (packageData.header.version >= 2)
	{
		auto exclude = buffer.ReadBool();
		auto autoSizeDisabled = buffer.ReadBool();
		auto mainGridIndex = buffer.ReadI16();
		if (!exclude || !autoSizeDisabled || !mainGridIndex)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "group v2 setup is truncated"));
		m_excludeInvisibles = exclude.Value();
		m_autoSizeDisabled = autoSizeDisabled.Value();
		m_mainGridIndex = mainGridIndex.Value();
	}
	return Format::TResult<void>::Success();
}

void CGGroup::SetVisible(bool visible)
{
	CGObject::SetVisible(visible);
	if (Parent() == nullptr) return;
	// A display gear can hide the group while its serialized visible flag remains
	// true. Propagate the effective display visibility so grouped children follow
	// controller pages such as PullToRefresh Header.c1 exactly.
	const bool effectiveVisible = DisplayObject() != nullptr && DisplayObject()->IsVisible();
	for (size_t index = 0; index < Parent()->ChildCount(); ++index)
	{
		CGObject* pChild = Parent()->ChildAt(index);
		if (pChild != nullptr && pChild->Group() == this) pChild->SetGroupVisible(effectiveVisible);
	}
}

void CGGroup::SetAlpha(float alpha)
{
	CGObject::SetAlpha(alpha);
	if (Parent() == nullptr) return;
	for (size_t index = 0; index < Parent()->ChildCount(); ++index)
	{
		CGObject* pChild = Parent()->ChildAt(index);
		if (pChild != nullptr && pChild->Group() == this) pChild->SetAlpha(Alpha());
	}
}

void CGGroup::SetTouchable(bool touchable)
{
	// Groups are layout-only objects in FairyGUI. Exported package data may still
	// carry the generic object's default touchable flag, but a group must never
	// intercept input intended for one of its members.
	(void)touchable;
	CGObject::SetTouchable(false);
}

void CGGroup::MoveMembers(float deltaX, float deltaY)
{
	if (m_updating || Parent() == nullptr || (deltaX == 0.0f && deltaY == 0.0f)) return;
	m_updating = true;
	for (size_t index = 0; index < Parent()->ChildCount(); ++index)
	{
		CGObject* pChild = Parent()->ChildAt(index);
		if (pChild != nullptr && pChild->Group() == this)
			pChild->SetPosition(pChild->Position().x + deltaX, pChild->Position().y + deltaY);
	}
	m_updating = false;
}

void CGGroup::SetPosition(float x, float y)
{
	const FVec2 previous = Position();
	CGObject::SetPosition(x, y);
	MoveMembers(x - previous.x, y - previous.y);
}

void CGGroup::SetSize(float width, float height)
{
	const FVec2 previous = Size();
	CGObject::SetSize(width, height);
	if (m_updating || Parent() == nullptr || m_layout == 0) return;
	const float deltaWidth = Size().x - previous.x;
	const float deltaHeight = Size().y - previous.y;
	if (deltaWidth == 0.0f && deltaHeight == 0.0f) return;
	std::vector<CGObject*> members;
	float total = 0.0f;
	size_t logicalMemberIndex = 0;
	size_t mainMemberIndex = static_cast<size_t>(-1);
	for (size_t index = 0; index < Parent()->ChildCount(); ++index)
	{
		CGObject* pChild = Parent()->ChildAt(index);
		if (pChild == nullptr || pChild->Group() != this) continue;
		const bool included = !m_excludeInvisibles || pChild->IsVisible();
		if (!included)
		{
			++logicalMemberIndex;
			continue;
		}
		members.push_back(pChild);
		if (m_mainGridIndex >= 0 && logicalMemberIndex == static_cast<size_t>(m_mainGridIndex))
			mainMemberIndex = members.size() - 1;
		total += m_layout == 1 ? pChild->Size().x : pChild->Size().y;
		++logicalMemberIndex;
	}
	m_updating = true;
	if (m_excludeInvisibles)
	{
		for (size_t index = 0; index < Parent()->ChildCount(); ++index)
		{
			CGObject* pChild = Parent()->ChildAt(index);
			if (pChild == nullptr || pChild->Group() != this || pChild->IsVisible()) continue;
			if (m_layout == 1)
				pChild->SetSize(pChild->Size().x, std::max(0.0f, pChild->Size().y + deltaHeight));
			else
				pChild->SetSize(std::max(0.0f, pChild->Size().x + deltaWidth), pChild->Size().y);
		}
	}
	if (members.empty())
	{
		m_updating = false;
		return;
	}
	float cursor = m_layout == 1 ? Position().x : Position().y;
	const float gap = static_cast<float>(m_layout == 1 ? m_columnGap : m_lineGap);
	const float available = std::max(0.0f,
		(m_layout == 1 ? Size().x : Size().y) - gap * static_cast<float>(members.size() - 1));
	std::vector<float> allocated(members.size(), 0.0f);
	const bool hasMain = m_mainGridIndex >= 0 && mainMemberIndex < members.size();
	const float adjustedTotal = hasMain
		? total - (m_layout == 1 ? members[mainMemberIndex]->Size().x
			: members[mainMemberIndex]->Size().y) + m_mainGridMinSize
		: total;
	if (hasMain && available >= adjustedTotal)
	{
		for (size_t index = 0; index < members.size(); ++index)
			allocated[index] = m_layout == 1 ? members[index]->Size().x : members[index]->Size().y;
		allocated[mainMemberIndex] = available - (adjustedTotal - m_mainGridMinSize);
	}
	else
	{
		float remaining = available;
		float remainingWeight = std::max(0.0f, adjustedTotal);
		for (size_t index = 0; index < members.size(); ++index)
		{
			const float source = hasMain && index == mainMemberIndex
				? m_mainGridMinSize : (m_layout == 1 ? members[index]->Size().x : members[index]->Size().y);
			allocated[index] = index + 1 == members.size() ? remaining
				: (remainingWeight > 0.0f ? std::round(source / remainingWeight * remaining) : 0.0f);
			remaining -= allocated[index];
			remainingWeight -= source;
		}
	}
	for (size_t index = 0; index < members.size(); ++index)
	{
		CGObject* pChild = members[index];
		const float resized = std::max(0.0f, allocated[index]);
		if (m_layout == 1)
		{
			pChild->SetPosition(cursor, pChild->Position().y);
			pChild->SetSize(resized, std::max(0.0f, pChild->Size().y + deltaHeight));
			if (resized != 0.0f) cursor += resized + m_columnGap;
		}
		else
		{
			pChild->SetPosition(pChild->Position().x, cursor);
			pChild->SetSize(std::max(0.0f, pChild->Size().x + deltaWidth), resized);
			if (resized != 0.0f) cursor += resized + m_lineGap;
		}
	}
	m_updating = false;
}

void CGGroup::LayoutMembers()
{
	if (m_updating || Parent() == nullptr) return;
	m_updating = true;
	float cursor = m_layout == 1 ? Position().x : Position().y;
	for (size_t index = 0; index < Parent()->ChildCount(); ++index)
	{
		CGObject* pChild = Parent()->ChildAt(index);
		if (pChild == nullptr || pChild->Group() != this || (m_excludeInvisibles && !pChild->IsVisible())) continue;
		if (m_layout == 1)
		{
			pChild->SetPosition(cursor, pChild->Position().y);
			if (pChild->Size().x != 0.0f) cursor += pChild->Size().x + m_columnGap;
		}
		else if (m_layout == 2)
		{
			pChild->SetPosition(pChild->Position().x, cursor);
			if (pChild->Size().y != 0.0f) cursor += pChild->Size().y + m_lineGap;
		}
	}
	m_updating = false;
	if (!m_autoSizeDisabled) UpdateBounds();
}

void CGGroup::UpdateBounds()
{
	if (Parent() == nullptr) return;
	float left = FLT_MAX, top = FLT_MAX, right = -FLT_MAX, bottom = -FLT_MAX;
	bool found = false;
	for (size_t index = 0; index < Parent()->ChildCount(); ++index)
	{
		CGObject* pChild = Parent()->ChildAt(index);
		if (pChild == nullptr || pChild->Group() != this || (m_excludeInvisibles && !pChild->IsVisible())) continue;
		left = std::min(left, pChild->Position().x);
		top = std::min(top, pChild->Position().y);
		right = std::max(right, pChild->Position().x + pChild->Size().x);
		bottom = std::max(bottom, pChild->Position().y + pChild->Size().y);
		found = true;
	}
	m_updating = true;
	CGObject::SetPosition(found ? left : 0.0f, found ? top : 0.0f);
	CGObject::SetSize(found ? right - left : 0.0f, found ? bottom - top : 0.0f);
	m_updating = false;
}
}
