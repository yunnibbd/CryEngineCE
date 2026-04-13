#include "StdAfx.h"
#include "UIWindow.h"

#include "Widgets/SScrollBox.h"
#include "Widgets/SSlider.h"
#include "Widgets/SSplitter.h"

namespace CryUI
{

void UIWindow::Resize(const FVector2f& size)
{
	m_size = size;
	if (m_root)
	{
		m_root->Arrange(FGeometry(FVector2f(0.0f, 0.0f), m_size));
	}
}

void UIWindow::Tick(float deltaTime)
{
	if (m_root && m_root->IsVisible())
	{
		m_root->Tick(deltaTime);
	}
}

void UIWindow::Paint(FDrawList& drawList)
{
	if (m_root && m_root->IsVisible())
	{
		m_root->Paint(drawList, 0);
	}
}

FReply UIWindow::RouteMouseMove(const FPointerEvent& event)
{
	return RouteMouseMoveRecursive(m_root, event);
}

FReply UIWindow::RouteMouseButtonDown(const FPointerEvent& event)
{
	const FReply reply = RouteMouseButtonDownRecursive(m_root, event);
	if (!reply.IsHandled())
	{
		SetFocusedWidget(nullptr);
	}
	return reply;
}

FReply UIWindow::RouteMouseButtonUp(const FPointerEvent& event)
{
	return RouteMouseButtonUpRecursive(m_root, event);
}

FReply UIWindow::RouteMouseWheel(const FPointerEvent& event)
{
	return RouteMouseWheelRecursive(m_root, event);
}

FReply UIWindow::RouteKeyDown(const FKeyEvent& event)
{
	if (m_focusedWidget && m_focusedWidget->IsVisible())
	{
		return m_focusedWidget->OnKeyDown(event);
	}
	return FReply::Unhandled();
}

FReply UIWindow::RouteChar(const FCharacterEvent& event)
{
	if (m_focusedWidget && m_focusedWidget->IsVisible())
	{
		return m_focusedWidget->OnChar(event);
	}
	return FReply::Unhandled();
}

void UIWindow::SetFocusedWidget(const TSharedPtr<SWidget>& widget)
{
	if (m_focusedWidget == widget)
		return;

	if (m_focusedWidget)
	{
		m_focusedWidget->OnFocusLost();
	}

	m_focusedWidget = widget;

	if (m_focusedWidget)
	{
		m_focusedWidget->OnFocusReceived();
	}
}

FReply UIWindow::RouteMouseMoveRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SCompoundWidget:
	{
		auto compound = std::static_pointer_cast<SCompoundWidget>(widget);
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseMoveRecursive(compound->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SPanel:
	{
		auto panel = std::static_pointer_cast<SPanel>(widget);
		if (panel)
		{
			const auto& children = panel->GetChildren();
			for (auto it = children.rbegin(); it != children.rend(); ++it)
			{
				const FReply reply = RouteMouseMoveRecursive(*it, event);
				if (reply.IsHandled())
					return reply;
			}
		}
		break;
	}

	case SWidgetType::eType_SScrollBox:
	{
		SScrollBox* scrollBox = static_cast<SScrollBox*>(widget.get());

		const bool allowEvent =
			scrollBox->IsDraggingScrollbar() ||
			scrollBox->HitTest(event.screenPosition);

		if (!allowEvent)
			return FReply::Unhandled();

		const FReply selfReply = scrollBox->OnMouseMove(event);
		if (selfReply.IsHandled())
			return selfReply;

		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseMoveRecursive(scrollBox->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	case SWidgetType::eType_SSlider:
	{
		SSlider* slider = static_cast<SSlider*>(widget.get());

		const bool allowEvent =
			slider->IsDraggingSlider() ||
			slider->HitTest(event.screenPosition);

		if (!allowEvent)
			return FReply::Unhandled();

		const FReply selfReply = slider->OnMouseMove(event);
		if (selfReply.IsHandled())
			return selfReply;

		return selfReply;
	}

	case SWidgetType::eType_SSplitter:
	{
		SSplitter* splitter = static_cast<SSplitter*>(widget.get());

		const bool allowEvent =
			splitter->IsDraggingSplitter() ||
			splitter->HitTest(event.screenPosition);

		if (!allowEvent)
			return FReply::Unhandled();

		const FReply selfReply = splitter->OnMouseMove(event);
		if (selfReply.IsHandled())
			return selfReply;

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseMoveRecursive(splitter->GetSecondChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseMoveRecursive(splitter->GetFirstChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	default:
		break;
	}

	return widget->OnMouseMove(event);
}

FReply UIWindow::RouteMouseButtonDownRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SCompoundWidget:
	{
		auto compound = std::static_pointer_cast<SCompoundWidget>(widget);
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(compound->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SPanel:
	{
		auto panel = std::static_pointer_cast<SPanel>(widget);
		if (panel)
		{
			const auto& children = panel->GetChildren();
			for (auto it = children.rbegin(); it != children.rend(); ++it)
			{
				const FReply reply = RouteMouseButtonDownRecursive(*it, event);
				if (reply.IsHandled())
					return reply;
			}
		}
		break;
	}

	case SWidgetType::eType_SScrollBox:
	{
		SScrollBox* scrollBox = static_cast<SScrollBox*>(widget.get());

		if (!scrollBox->HitTest(event.screenPosition))
			return FReply::Unhandled();

		const FReply selfReply = scrollBox->OnMouseButtonDown(event);
		if (selfReply.IsHandled())
		{
			if (widget->SupportsKeyboardFocus())
			{
				SetFocusedWidget(widget);
			}
			return selfReply;
		}

		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(scrollBox->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	case SWidgetType::eType_SSlider:
	{
		SSlider* slider = static_cast<SSlider*>(widget.get());

		if (!slider->HitTest(event.screenPosition))
			return FReply::Unhandled();

		const FReply selfReply = slider->OnMouseButtonDown(event);
		if (selfReply.IsHandled())
		{
			if (widget->SupportsKeyboardFocus())
			{
				SetFocusedWidget(widget);
			}
			return selfReply;
		}

		return selfReply;
	}

	case SWidgetType::eType_SSplitter:
	{
		SSplitter* splitter = static_cast<SSplitter*>(widget.get());

		if (!splitter->HitTest(event.screenPosition))
			return FReply::Unhandled();

		const FReply selfReply = splitter->OnMouseButtonDown(event);
		if (selfReply.IsHandled())
		{
			if (widget->SupportsKeyboardFocus())
			{
				SetFocusedWidget(widget);
			}
			return selfReply;
		}

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(splitter->GetSecondChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(splitter->GetFirstChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	default:
		break;
	}

	const FReply selfReply = widget->OnMouseButtonDown(event);
	if (selfReply.IsHandled())
	{
		if (widget->SupportsKeyboardFocus())
		{
			SetFocusedWidget(widget);
		}
	}

	return selfReply;
}

FReply UIWindow::RouteMouseButtonUpRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SCompoundWidget:
	{
		auto compound = std::static_pointer_cast<SCompoundWidget>(widget);
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(compound->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SPanel:
	{
		auto panel = std::static_pointer_cast<SPanel>(widget);
		if (panel)
		{
			const auto& children = panel->GetChildren();
			for (auto it = children.rbegin(); it != children.rend(); ++it)
			{
				const FReply reply = RouteMouseButtonUpRecursive(*it, event);
				if (reply.IsHandled())
					return reply;
			}
		}
		break;
	}

	case SWidgetType::eType_SScrollBox:
	{
		SScrollBox* scrollBox = static_cast<SScrollBox*>(widget.get());

		const bool allowEvent =
			scrollBox->IsDraggingScrollbar() ||
			scrollBox->HitTest(event.screenPosition);

		if (!allowEvent)
			return FReply::Unhandled();

		const FReply selfReply = scrollBox->OnMouseButtonUp(event);
		if (selfReply.IsHandled())
			return selfReply;

		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(scrollBox->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	case SWidgetType::eType_SSlider:
	{
		SSlider* slider = static_cast<SSlider*>(widget.get());

		const bool allowEvent =
			slider->IsDraggingSlider() ||
			slider->HitTest(event.screenPosition);

		if (!allowEvent)
			return FReply::Unhandled();

		const FReply selfReply = slider->OnMouseButtonUp(event);
		if (selfReply.IsHandled())
			return selfReply;

		return selfReply;
	}

	case SWidgetType::eType_SSplitter:
	{
		SSplitter* splitter = static_cast<SSplitter*>(widget.get());

		const bool allowEvent =
			splitter->IsDraggingSplitter() ||
			splitter->HitTest(event.screenPosition);

		if (!allowEvent)
			return FReply::Unhandled();

		const FReply selfReply = splitter->OnMouseButtonUp(event);
		if (selfReply.IsHandled())
			return selfReply;

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(splitter->GetSecondChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(splitter->GetFirstChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	default:
		break;
	}

	return widget->OnMouseButtonUp(event);
}

FReply UIWindow::RouteMouseWheelRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SPanel:
	{
		SPanel* panel = static_cast<SPanel*>(widget.get());
		const auto& children = panel->GetChildren();
		for (auto it = children.rbegin(); it != children.rend(); ++it)
		{
			const FReply reply = RouteMouseWheelRecursive(*it, event);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SCompoundWidget:
	{
		SCompoundWidget* compound = static_cast<SCompoundWidget*>(widget.get());
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseWheelRecursive(compound->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SScrollBox:
	{
		SScrollBox* scrollBox = static_cast<SScrollBox*>(widget.get());

		if (!scrollBox->HitTest(event.screenPosition))
			return FReply::Unhandled();

		// 先让子节点有机会处理
		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseWheelRecursive(scrollBox->GetChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		// 子节点没处理，再由 ScrollBox 自己处理滚轮
		return scrollBox->OnMouseWheel(event);
	}

	case SWidgetType::eType_SSplitter:
	{
		SSplitter* splitter = static_cast<SSplitter*>(widget.get());

		if (!splitter->HitTest(event.screenPosition))
			return FReply::Unhandled();

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseWheelRecursive(splitter->GetSecondChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseWheelRecursive(splitter->GetFirstChild(), event);
			if (reply.IsHandled())
				return reply;
		}

		break;
	}

	default:
		break;
	}

	return widget->OnMouseWheel(event);
}

}