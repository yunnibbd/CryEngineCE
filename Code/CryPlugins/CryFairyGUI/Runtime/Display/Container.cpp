#include "Container.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
FRect IntersectRectangles(const FRect& lhs, const FRect& rhs)
{
	const float left = std::max(lhs.x, rhs.x);
	const float top = std::max(lhs.y, rhs.y);
	const float right = std::min(lhs.x + lhs.width, rhs.x + rhs.width);
	const float bottom = std::min(lhs.y + lhs.height, rhs.y + rhs.height);
	return { left, top, std::max(0.0f, right - left), std::max(0.0f, bottom - top) };
}

float SelectLeadingSoftness(float lhsEdge, float lhsSoftness, float rhsEdge, float rhsSoftness)
{
	if (lhsEdge > rhsEdge) return lhsSoftness;
	if (rhsEdge > lhsEdge) return rhsSoftness;
	return std::max(lhsSoftness, rhsSoftness);
}

float SelectTrailingSoftness(float lhsEdge, float lhsSoftness, float rhsEdge, float rhsSoftness)
{
	if (lhsEdge < rhsEdge) return lhsSoftness;
	if (rhsEdge < lhsEdge) return rhsSoftness;
	return std::max(lhsSoftness, rhsSoftness);
}

FClipState IntersectClips(const FClipState& lhs, const FClipState& rhs)
{
	if (!lhs.enabled) return rhs;
	if (!rhs.enabled) return lhs;
	FClipState result;
	result.enabled = true;
	result.rectangle = IntersectRectangles(lhs.rectangle, rhs.rectangle);
	const float lhsRight = lhs.rectangle.x + lhs.rectangle.width;
	const float rhsRight = rhs.rectangle.x + rhs.rectangle.width;
	const float lhsBottom = lhs.rectangle.y + lhs.rectangle.height;
	const float rhsBottom = rhs.rectangle.y + rhs.rectangle.height;
	result.softness.left = SelectLeadingSoftness(lhs.rectangle.x, lhs.softness.left,
		rhs.rectangle.x, rhs.softness.left);
	result.softness.top = SelectLeadingSoftness(lhs.rectangle.y, lhs.softness.top,
		rhs.rectangle.y, rhs.softness.top);
	result.softness.right = SelectTrailingSoftness(lhsRight, lhs.softness.right,
		rhsRight, rhs.softness.right);
	result.softness.bottom = SelectTrailingSoftness(lhsBottom, lhs.softness.bottom,
		rhsBottom, rhs.softness.bottom);
	return result;
}
}

bool CContainer::AddChild(const std::shared_ptr<CDisplayObject>& child)
{
	return AddChildAt(child, m_children.size());
}

bool CContainer::AddChildAt(const std::shared_ptr<CDisplayObject>& child, size_t index)
{
	if (!child || child.get() == this || index > m_children.size() || WouldCreateCycle(child.get()))
	{
		return false;
	}
	if (child->m_pParent != nullptr)
	{
		child->m_pParent->RemoveChild(child.get());
	}
	m_children.insert(m_children.begin() + index, child);
	child->m_pParent = this;
	child->MarkDirty(EDirtyFlag::Transform);
	MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Order | EDirtyFlag::HitTest);
	return true;
}

bool CContainer::SetChildIndex(CDisplayObject* pChild, size_t index)
{
	if (pChild == nullptr || index >= m_children.size()) return false;
	const auto iterator = std::find_if(m_children.begin(), m_children.end(),
		[pChild](const std::shared_ptr<CDisplayObject>& child) { return child.get() == pChild; });
	if (iterator == m_children.end()) return false;
	const size_t oldIndex = static_cast<size_t>(iterator - m_children.begin());
	if (oldIndex == index) return true;
	std::shared_ptr<CDisplayObject> child = std::move(*iterator);
	m_children.erase(iterator);
	m_children.insert(m_children.begin() + index, std::move(child));
	MarkDirty(EDirtyFlag::Order | EDirtyFlag::HitTest);
	return true;
}

std::shared_ptr<CDisplayObject> CContainer::RemoveChild(CDisplayObject* pChild)
{
	const auto iterator = std::find_if(m_children.begin(), m_children.end(),
		[pChild](const std::shared_ptr<CDisplayObject>& child) { return child.get() == pChild; });
	if (iterator == m_children.end())
	{
		return {};
	}
	std::shared_ptr<CDisplayObject> result = *iterator;
	m_children.erase(iterator);
	if (m_pMask == result.get())
	{
		m_pMask = nullptr;
		m_maskInverted = false;
	}
	result->m_pParent = nullptr;
	result->MarkDirty(EDirtyFlag::Transform);
	MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Order | EDirtyFlag::HitTest);
	return result;
}

void CContainer::RemoveAllChildren()
{
	for (const std::shared_ptr<CDisplayObject>& child : m_children)
	{
		child->m_pParent = nullptr;
		child->MarkDirty(EDirtyFlag::Transform);
	}
	m_children.clear();
	m_pMask = nullptr;
	m_maskInverted = false;
	MarkDirty(EDirtyFlag::Layout | EDirtyFlag::Order | EDirtyFlag::HitTest);
}

CDisplayObject* CContainer::ChildAt(size_t index) const
{
	return index < m_children.size() ? m_children[index].get() : nullptr;
}

void CContainer::SetClipRectangle(const FRect& rectangle, const FVec2& softness)
{
	m_clipRectangle = rectangle;
	m_clipSoftness = {
		std::isfinite(softness.x) ? std::max(0.0f, softness.x) : 0.0f,
		std::isfinite(softness.y) ? std::max(0.0f, softness.y) : 0.0f
	};
	m_clipEnabled = true;
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
}

void CContainer::ClearClipRectangle()
{
	m_clipEnabled = false;
	m_clipSoftness = {};
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
}

bool CContainer::SetMask(CDisplayObject* pMask, bool inverted)
{
	if (pMask == nullptr)
	{
		ClearMask();
		return true;
	}
	const auto found = std::find_if(m_children.begin(), m_children.end(),
		[pMask](const std::shared_ptr<CDisplayObject>& child) { return child.get() == pMask; });
	if (found == m_children.end()) return false;
	m_pMask = pMask;
	m_maskInverted = inverted;
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
	return true;
}

void CContainer::ClearMask()
{
	if (m_pMask == nullptr) return;
	m_pMask = nullptr;
	m_maskInverted = false;
	MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
}

void CContainer::SetPixelHitTest(FPixelHitTestData data, const FVec2& offset,
	const FVec2& sourceSize)
{
	m_shapeHitTest.reset();
	m_pPixelHitTest = std::make_unique<FPixelHitTestData>(std::move(data));
	m_hitTestOffset = offset;
	m_hitTestSourceSize = sourceSize;
	MarkDirty(EDirtyFlag::HitTest);
}

bool CContainer::SetShapeHitTest(const std::shared_ptr<CDisplayObject>& shape)
{
	if (!shape)
	{
		ClearHitTest();
		return true;
	}
	bool isDescendant = false;
	for (CDisplayObject* pObject = shape.get(); pObject != nullptr; pObject = pObject->Parent())
	{
		if (pObject == this)
		{
			isDescendant = true;
			break;
		}
	}
	if (!isDescendant) return false;
	m_pPixelHitTest.reset();
	m_shapeHitTest = shape;
	m_hitTestOffset = {};
	m_hitTestSourceSize = {};
	MarkDirty(EDirtyFlag::HitTest);
	return true;
}

void CContainer::ClearHitTest()
{
	if (!m_pPixelHitTest && m_shapeHitTest.expired()) return;
	m_pPixelHitTest.reset();
	m_shapeHitTest.reset();
	m_hitTestOffset = {};
	m_hitTestSourceSize = {};
	MarkDirty(EDirtyFlag::HitTest);
}

CDisplayObject* CContainer::HitTest(const FVec2& stagePoint)
{
	if (!m_visible || !m_touchable)
	{
		return nullptr;
	}
	UpdateWorldTransform();
	if (m_clipEnabled && !TransformBounds(m_worldTransform, m_clipRectangle).Contains(stagePoint))
	{
		return nullptr;
	}
	if (m_pMask != nullptr)
	{
		const bool maskContainsPoint = m_pMask->ContainsPoint(stagePoint);
		if (maskContainsPoint == m_maskInverted) return nullptr;
	}
	if (m_pPixelHitTest != nullptr
		&& !m_pPixelHitTest->Contains(GlobalToLocal(stagePoint), m_size,
			m_hitTestSourceSize, m_hitTestOffset))
	{
		return nullptr;
	}
	if (std::shared_ptr<CDisplayObject> shape = m_shapeHitTest.lock())
	{
		bool isDescendant = false;
		for (CDisplayObject* pObject = shape.get(); pObject != nullptr; pObject = pObject->Parent())
		{
			if (pObject == this)
			{
				isDescendant = true;
				break;
			}
		}
		if (!isDescendant || !shape->HitTestGeometry(stagePoint)) return nullptr;
	}
	for (auto iterator = m_children.rbegin(); iterator != m_children.rend(); ++iterator)
	{
		if (iterator->get() == m_pMask) continue;
		if (CDisplayObject* pResult = (*iterator)->HitTest(stagePoint))
		{
			return pResult;
		}
	}
	return m_opaque ? CDisplayObject::HitTest(stagePoint) : nullptr;
}

void CContainer::OnRender(CDrawList& drawList, const FClipState& inheritedClip)
{
	FClipState childClip = inheritedClip;
	if (m_clipEnabled)
	{
		const FRect worldClip = TransformBounds(m_worldTransform, m_clipRectangle);
		const float worldSoftnessX = std::fabs(m_worldTransform.m00) * m_clipSoftness.x
			+ std::fabs(m_worldTransform.m01) * m_clipSoftness.y;
		const float worldSoftnessY = std::fabs(m_worldTransform.m10) * m_clipSoftness.x
			+ std::fabs(m_worldTransform.m11) * m_clipSoftness.y;
		FClipState ownClip;
		ownClip.rectangle = worldClip;
		ownClip.softness = { worldSoftnessX, worldSoftnessY, worldSoftnessX, worldSoftnessY };
		ownClip.enabled = true;
		childClip = IntersectClips(inheritedClip, ownClip);
	}
	if (childClip.enabled && childClip.rectangle.IsEmpty())
	{
		return;
	}
	const CDrawList::FMaskState inheritedMask = drawList.MaskState();
	if (m_pMask != nullptr
		&& inheritedMask.operation != FDrawState::EMaskOperation::Push
		&& inheritedMask.operation != FDrawState::EMaskOperation::Pop)
	{
		const uint8_t parentReference = inheritedMask.operation == FDrawState::EMaskOperation::Test
			? inheritedMask.stencilReference : 0;
		if (parentReference >= 254) return;
		const uint8_t maskReference = static_cast<uint8_t>(parentReference + 1);
		drawList.SetMaskState({ FDrawState::EMaskOperation::Push, maskReference });
		m_pMask->Render(drawList, childClip);
		const uint8_t contentReference = m_maskInverted ? parentReference : maskReference;
		drawList.SetMaskState({ FDrawState::EMaskOperation::Test, contentReference });
		for (const std::shared_ptr<CDisplayObject>& child : m_children)
		{
			if (child.get() != m_pMask) child->Render(drawList, childClip);
		}
		drawList.SetMaskState({ FDrawState::EMaskOperation::Pop, maskReference });
		m_pMask->Render(drawList, childClip);
		drawList.SetMaskState(inheritedMask);
		return;
	}
	for (const std::shared_ptr<CDisplayObject>& child : m_children)
	{
		if (child.get() != m_pMask) child->Render(drawList, childClip);
	}
}

bool CContainer::WouldCreateCycle(const CDisplayObject* pChild) const
{
	for (const CDisplayObject* pAncestor = this; pAncestor != nullptr; pAncestor = pAncestor->Parent())
	{
		if (pAncestor == pChild)
		{
			return true;
		}
	}
	return false;
}
}
