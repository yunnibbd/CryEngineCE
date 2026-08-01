#include "DisplayObject.h"

#include "Container.h"

#include <algorithm>

namespace Cry::FairyGUI
{
void CDisplayObject::SetPosition(const FVec2& position)
{
	if (m_position.x != position.x || m_position.y != position.y)
	{
		m_position = position;
		MarkDirty(EDirtyFlag::Transform);
	}
}

void CDisplayObject::SetSize(const FVec2& size)
{
	const FVec2 sanitized = { std::max(0.0f, size.x), std::max(0.0f, size.y) };
	if (m_size.x != sanitized.x || m_size.y != sanitized.y)
	{
		m_size = sanitized;
		MarkDirty(EDirtyFlag::Transform | EDirtyFlag::Visual | EDirtyFlag::HitTest);
	}
}

void CDisplayObject::SetScale(const FVec2& scale)
{
	if (m_scale.x != scale.x || m_scale.y != scale.y)
	{
		m_scale = scale;
		MarkDirty(EDirtyFlag::Transform);
	}
}

void CDisplayObject::SetSkew(const FVec2& skew)
{
	if (m_skew.x != skew.x || m_skew.y != skew.y)
	{
		m_skew = skew;
		MarkDirty(EDirtyFlag::Transform);
	}
}

void CDisplayObject::SetRotation(float degrees)
{
	if (m_rotation != degrees)
	{
		m_rotation = degrees;
		MarkDirty(EDirtyFlag::Transform);
	}
}

void CDisplayObject::SetPivot(const FVec2& pivot, bool asAnchor)
{
	if (m_pivot.x != pivot.x || m_pivot.y != pivot.y || m_pivotAsAnchor != asAnchor)
	{
		m_pivot = pivot;
		m_pivotAsAnchor = asAnchor;
		MarkDirty(EDirtyFlag::Transform);
	}
}

void CDisplayObject::SetAlpha(float alpha)
{
	const float sanitized = std::max(0.0f, std::min(1.0f, alpha));
	if (m_alpha != sanitized)
	{
		m_alpha = sanitized;
		MarkDirty(EDirtyFlag::Transform | EDirtyFlag::Visual);
	}
}

void CDisplayObject::SetVisible(bool visible)
{
	if (m_visible != visible)
	{
		m_visible = visible;
		MarkDirty(EDirtyFlag::Visual | EDirtyFlag::HitTest);
	}
}

FRect CDisplayObject::WorldBounds()
{
	UpdateWorldTransform();
	return TransformBounds(m_worldTransform, LocalBounds());
}

FVec2 CDisplayObject::GlobalToLocal(const FVec2& point)
{
	UpdateWorldTransform();
	FMatrix2D inverse;
	return m_worldTransform.TryInverse(inverse) ? inverse.TransformPoint(point) : FVec2{};
}

CDisplayObject* CDisplayObject::HitTest(const FVec2& stagePoint)
{
	if (!m_visible || !m_touchable)
	{
		return nullptr;
	}
	return ContainsPoint(stagePoint) ? this : nullptr;
}

bool CDisplayObject::ContainsPoint(const FVec2& stagePoint)
{
	if (!m_visible)
	{
		return false;
	}
	return HitTestGeometry(stagePoint);
}

bool CDisplayObject::HitTestGeometry(const FVec2& stagePoint)
{
	UpdateWorldTransform();
	FMatrix2D inverse;
	if (!m_worldTransform.TryInverse(inverse))
	{
		return false;
	}
	return LocalBounds().Contains(inverse.TransformPoint(stagePoint));
}

void CDisplayObject::Render(CDrawList& drawList, const FClipState& inheritedClip)
{
	if (!m_visible || m_alpha <= 0.0f)
	{
		return;
	}
	UpdateWorldTransform();
	OnRender(drawList, inheritedClip);
}

void CDisplayObject::MarkDirty(EDirtyFlag flags)
{
	m_dirty |= flags;
	if (m_pParent != nullptr && (HasDirtyFlag(flags, EDirtyFlag::Transform) || HasDirtyFlag(flags, EDirtyFlag::Layout)))
	{
		m_pParent->MarkDirty(EDirtyFlag::Layout | EDirtyFlag::HitTest);
	}
}

void CDisplayObject::UpdateWorldTransform()
{
	uint64_t parentRevision = 0;
	if (m_pParent != nullptr)
	{
		m_pParent->UpdateWorldTransform();
		parentRevision = m_pParent->m_worldRevision;
	}
	if (!HasDirtyFlag(m_dirty, EDirtyFlag::Transform) && parentRevision == m_parentWorldRevision)
	{
		return;
	}
	const FVec2 pivotOffset = { m_pivot.x * m_size.x, m_pivot.y * m_size.y };
	FVec2 position = m_position;
	// FairyGUI stores x/y as the top-left corner unless pivotAsAnchor is set.
	// The display transform itself is pivot based, so a non-anchor pivot must be
	// translated back by the pixel pivot offset.  With pivotAsAnchor the stored
	// position already is the pivot position and must not be offset.
	if (!m_pivotAsAnchor)
	{
		position = position + pivotOffset;
	}
	const FMatrix2D local = FMatrix2D::FromTransform(position, m_scale, m_rotation, pivotOffset, m_skew);
	if (m_pParent != nullptr)
	{
		m_worldTransform = m_pParent->m_worldTransform * local;
		m_worldAlpha = m_pParent->m_worldAlpha * m_alpha;
	}
	else
	{
		m_worldTransform = local;
		m_worldAlpha = m_alpha;
	}
	m_parentWorldRevision = parentRevision;
	++m_worldRevision;
	m_dirty = static_cast<EDirtyFlag>(static_cast<uint16_t>(m_dirty)
		& ~static_cast<uint16_t>(EDirtyFlag::Transform));
}
}
