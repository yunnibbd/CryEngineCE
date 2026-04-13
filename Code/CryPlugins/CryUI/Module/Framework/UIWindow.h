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
	void SetRoot(const TSharedPtr<SWidget>& widget)
	{
		m_root = widget;
	}

	TSharedPtr<SWidget> GetRoot() const
	{
		return m_root;
	}

	TSharedPtr<SWidget> GetFocusedWidget() const
	{
		return m_focusedWidget;
	}

	void Resize(const FVector2f& size);

	void Tick(float deltaTime);

	void Paint(FDrawList& drawList);

	FReply RouteMouseMove(const FPointerEvent& event);

	FReply RouteMouseButtonDown(const FPointerEvent& event);

	FReply RouteMouseButtonUp(const FPointerEvent& event);

	FReply RouteMouseWheel(const FPointerEvent& event);

	FReply RouteKeyDown(const FKeyEvent& event);

	FReply RouteChar(const FCharacterEvent& event);

	void SetFocusedWidget(const TSharedPtr<SWidget>& widget);

private:
	FReply RouteMouseMoveRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event);
	FReply RouteMouseButtonDownRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event);
	FReply RouteMouseButtonUpRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event);
	FReply RouteMouseWheelRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event);

private:
	TSharedPtr<SWidget> m_root;
	TSharedPtr<SWidget> m_focusedWidget;
	FVector2f m_size = FVector2f(1920.0f, 1080.0f);
};

}