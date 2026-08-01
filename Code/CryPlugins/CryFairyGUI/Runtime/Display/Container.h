#pragma once

#include "DisplayObject.h"
#include "HitTest.h"

#include <memory>
#include <vector>

namespace Cry::FairyGUI
{
class CContainer : public CDisplayObject
{
public:
	bool AddChild(const std::shared_ptr<CDisplayObject>& child);
	bool AddChildAt(const std::shared_ptr<CDisplayObject>& child, size_t index);
	bool SetChildIndex(CDisplayObject* pChild, size_t index);
	std::shared_ptr<CDisplayObject> RemoveChild(CDisplayObject* pChild);
	void RemoveAllChildren();
	size_t ChildCount() const { return m_children.size(); }
	CDisplayObject* ChildAt(size_t index) const;

	void SetClipRectangle(const FRect& rectangle, const FVec2& softness = {});
	void ClearClipRectangle();
	void SetOpaque(bool opaque) { m_opaque = opaque; MarkDirty(EDirtyFlag::HitTest); }
	bool IsOpaque() const { return m_opaque; }
	bool SetMask(CDisplayObject* pMask, bool inverted = false);
	void ClearMask();
	bool IsMaskInverted() const { return m_maskInverted; }
	void SetPixelHitTest(FPixelHitTestData data, const FVec2& offset, const FVec2& sourceSize);
	bool SetShapeHitTest(const std::shared_ptr<CDisplayObject>& shape);
	void ClearHitTest();
	bool HasPixelHitTest() const { return static_cast<bool>(m_pPixelHitTest); }
	bool HasShapeHitTest() const { return !m_shapeHitTest.expired(); }
	CDisplayObject* HitTest(const FVec2& stagePoint) override;

protected:
	void OnRender(CDrawList& drawList, const FClipState& clip) override;

private:
	bool WouldCreateCycle(const CDisplayObject* pChild) const;
	std::vector<std::shared_ptr<CDisplayObject>> m_children;
	FRect m_clipRectangle;
	FVec2 m_clipSoftness;
	bool m_clipEnabled = false;
	bool m_opaque = true;
	CDisplayObject* m_pMask = nullptr;
	bool m_maskInverted = false;
	std::unique_ptr<FPixelHitTestData> m_pPixelHitTest;
	std::weak_ptr<CDisplayObject> m_shapeHitTest;
	FVec2 m_hitTestOffset;
	FVec2 m_hitTestSourceSize;
};
}
