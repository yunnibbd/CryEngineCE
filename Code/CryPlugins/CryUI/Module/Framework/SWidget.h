#pragma once

#include <memory>
#include <vector>
#include "Core/UIEvents.h"
#include "Core/UIReply.h"
#include "Core/UIDrawList.h"
#include "Core/UIGeometry.h"
#include "Core/UIDrawElement.h"

namespace CryUI
{

enum SWidgetType
{
	eType_SWidget,
	eType_ProgressBar,
	eType_Dialog,
	eType_PopupLayer,
	eType_SCompoundWidget,
	eType_SPanel,
	eType_SScrollBox,
	eType_SSlider,
	eType_SSplitter,
};

class SWidget
{
public:
	virtual ~SWidget() = default;

	virtual const SWidgetType getType() const
	{
		return SWidgetType::eType_SWidget;
	}

	virtual bool IsVisible() const { return m_visible; }
	virtual void Arrange(const FGeometry& allottedGeometry) 
	{
		m_geometry = allottedGeometry;
	}
	virtual void Tick(float deltaTime) {}
	virtual void Paint(FDrawList& drawList, int layer) {}

	virtual FReply OnMouseMove(const FPointerEvent& event)
	{
		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event)
	{
		return FReply::Unhandled();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event)
	{
		return FReply::Unhandled();
	}

	virtual FReply OnMouseWheel(const FPointerEvent& event)
	{
		return FReply::Unhandled();
	}

	virtual bool SupportsKeyboardFocus() const
	{
		return false;
	}

	virtual void OnFocusReceived() {}
	virtual void OnFocusLost() {}

	virtual FReply OnKeyDown(const FKeyEvent& event)
	{
		return FReply::Unhandled();
	}

	virtual FReply OnChar(const FCharacterEvent& event)
	{
		return FReply::Unhandled();
	}

	bool HitTest(const FVector2f& point) const
	{
		return m_geometry.ToRect().Contains(point);
	}

	const FGeometry& GetGeometry() const
	{
		return m_geometry;
	}

	virtual FVector2f ComputeDesiredSize() const
	{
		return FVector2f(0.0f, 0.0f);
	}

	void SetClipToBounds(bool enabled)
	{
		m_clipToBounds = enabled;
	}

	bool GetClipToBounds() const
	{
		return m_clipToBounds;
	}

	void SetVisible(bool isVisible)
	{
		m_visible = isVisible;
	}

public:
	virtual void SetRenderOpacity(float opacity) { m_opacity = opacity; }
	virtual float GetRenderOpacity() const { return m_opacity; }

protected:
	FGeometry m_geometry;
	bool m_visible = true;
	bool m_clipToBounds = false;
	float m_opacity = 1.0f;
};

}