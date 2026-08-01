#pragma once

#include "../Foundation/DirtyFlags.h"
#include "../Foundation/UIEnums.h"
#include "../Foundation/UIMath.h"
#include "../Rendering/DrawList.h"

#include <string>

namespace Cry::FairyGUI
{
class CContainer;
class CGObject;

class CDisplayObject
{
public:
	virtual ~CDisplayObject() = default;

	void SetName(std::string name) { m_name = std::move(name); }
	const std::string& Name() const { return m_name; }
	void SetPosition(const FVec2& position);
	void SetSize(const FVec2& size);
	void SetScale(const FVec2& scale);
	void SetSkew(const FVec2& skew);
	void SetRotation(float degrees);
	void SetPivot(const FVec2& pivot, bool asAnchor);
	void SetAlpha(float alpha);
	void SetVisible(bool visible);
	void SetTouchable(bool touchable) { m_touchable = touchable; }
	void SetBlendMode(EBlendMode blendMode) { m_blendMode = blendMode; MarkDirty(EDirtyFlag::Visual); }

	const FVec2& Position() const { return m_position; }
	const FVec2& Size() const { return m_size; }
	const FVec2& Scale() const { return m_scale; }
	const FVec2& Skew() const { return m_skew; }
	const FVec2& Pivot() const { return m_pivot; }
	bool PivotAsAnchor() const { return m_pivotAsAnchor; }
	float Rotation() const { return m_rotation; }
	float Alpha() const { return m_alpha; }
	const FMatrix2D& WorldTransform() const { return m_worldTransform; }
	float WorldAlpha() const { return m_worldAlpha; }
	bool IsVisible() const { return m_visible; }
	bool IsTouchable() const { return m_touchable; }
	CContainer* Parent() const { return m_pParent; }
	CGObject* Owner() const { return m_pOwner; }
	void SetOwner(CGObject* pOwner) { m_pOwner = pOwner; }

	FRect LocalBounds() const { return { 0.0f, 0.0f, m_size.x, m_size.y }; }
	FRect WorldBounds();
	FVec2 GlobalToLocal(const FVec2& point);
	FVec2 LocalToGlobal(const FVec2& point) { UpdateWorldTransform(); return m_worldTransform.TransformPoint(point); }

	virtual CDisplayObject* HitTest(const FVec2& stagePoint);
	virtual bool ContainsPoint(const FVec2& stagePoint);
	// Geometry-only hit testing intentionally ignores visible/touchable state. It
	// is used when a component designates another child as its hit-area shape.
	virtual bool HitTestGeometry(const FVec2& stagePoint);
	virtual void Render(CDrawList& drawList, const FClipState& inheritedClip = {});

protected:
	friend class CContainer;
	void MarkDirty(EDirtyFlag flags);
	void UpdateWorldTransform();
	virtual void OnRender(CDrawList& drawList, const FClipState& clip) { (void)drawList; (void)clip; }

	FVec2 m_position;
	FVec2 m_size;
	FVec2 m_scale = { 1.0f, 1.0f };
	FVec2 m_skew;
	FVec2 m_pivot;
	float m_rotation = 0.0f;
	float m_alpha = 1.0f;
	float m_worldAlpha = 1.0f;
	bool m_pivotAsAnchor = false;
	bool m_visible = true;
	bool m_touchable = true;
	EBlendMode m_blendMode = EBlendMode::NormalPremultiplied;
	EDirtyFlag m_dirty = EDirtyFlag::All;
	FMatrix2D m_worldTransform;
	uint64_t m_worldRevision = 0;
	uint64_t m_parentWorldRevision = 0;
	CContainer* m_pParent = nullptr;
	CGObject* m_pOwner = nullptr;
	std::string m_name;
};
}
