#pragma once

#include "SWidget.h"
#include "SCompoundWidget.h"
#include "SPanel.h"
#include "Core/UIReply.h"
#include "Core/UIEvents.h"

namespace CryUI
{

class UIWindow
{
public:
	void SetRoot(const std::shared_ptr<SWidget>& widget)
	{
		m_root = widget;
	}

	std::shared_ptr<SWidget> GetRoot() const
	{
		return m_root;
	}

	void Resize(const FVector2f& size)
	{
		m_size = size;
		if (m_root)
		{
			m_root->Arrange(FGeometry(FVector2f(0.0f, 0.0f), m_size));
		}
	}

	void Tick(float deltaTime)
	{
		if (m_root && m_root->IsVisible())
		{
			m_root->Tick(deltaTime);
		}
	}

	void Paint(FDrawList& drawList)
	{
		if (m_root && m_root->IsVisible())
		{
			m_root->Paint(drawList, 0);
		}
	}

	FReply RouteMouseMove(const FPointerEvent& event)
	{
		return RouteMouseMoveRecursive(m_root, event);
	}

	FReply RouteMouseButtonDown(const FPointerEvent& event)
	{
		return RouteMouseButtonDownRecursive(m_root, event);
	}

	FReply RouteMouseButtonUp(const FPointerEvent& event)
	{
		return RouteMouseButtonUpRecursive(m_root, event);
	}

	FReply RouteMouseWheel(const FPointerEvent& event)
	{
		return RouteMouseWheelRecursive(m_root, event);
	}


private:

	FReply RouteMouseMoveRecursive(const std::shared_ptr<SWidget>& widget, const FPointerEvent& event);

	FReply RouteMouseButtonDownRecursive(const std::shared_ptr<SWidget>& widget, const FPointerEvent& event);
	
	FReply RouteMouseButtonUpRecursive(const std::shared_ptr<SWidget>& widget, const FPointerEvent& event);

	FReply RouteMouseWheelRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event);

private:
	std::shared_ptr<SWidget> m_root;
	FVector2f m_size = FVector2f(1920.0f, 1080.0f);
};

}