#include "StdAfx.h"
#include "UIWindow.h"

#include "Widgets/SScrollBox.h"
#include "Widgets/SSlider.h"
#include "Widgets/SSplitter.h"
#include "Widgets/SDialog.h"
#include "Widgets/SPopupLayer.h"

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

void UIWindow::SetCapturedWidget(const TSharedPtr<SWidget>& widget)
{
	m_capturedWidget = widget;
}

void UIWindow::ClearCapturedWidget()
{
	m_capturedWidget.reset();
}

void UIWindow::ApplyReply(const TSharedPtr<SWidget>& sourceWidget, const FReply& reply)
{
	if (!reply.IsHandled() || !sourceWidget)
		return;

	if (reply.WantsKeyboardFocus())
	{
		SetFocusedWidget(sourceWidget);
	}

	if (reply.WantsMouseCapture())
	{
		SetCapturedWidget(sourceWidget);
	}

	if (reply.WantsMouseRelease())
	{
		if (m_capturedWidget == sourceWidget)
		{
			ClearCapturedWidget();
		}
	}
}

FReply UIWindow::RouteMouseMove(const FPointerEvent& event)
{
	TSharedPtr<SWidget> handledWidget;

	if (m_capturedWidget && m_capturedWidget->IsVisible())
	{
		const FReply reply = m_capturedWidget->OnMouseMove(event);
		if (reply.IsHandled())
		{
			handledWidget = m_capturedWidget;
		}

		m_hoveredWidget = handledWidget;
		return reply;
	}

	const FReply reply = RouteMouseMoveRecursive(m_root, event, &handledWidget);
	m_hoveredWidget = handledWidget;
	return reply;
}

FReply UIWindow::RouteMouseButtonDown(const FPointerEvent& event)
{
	TSharedPtr<SWidget> handledWidget;
	const FReply reply = RouteMouseButtonDownRecursive(m_root, event, &handledWidget);

	if (reply.IsHandled() && handledWidget)
	{
		ApplyReply(handledWidget, reply);

		// 向后兼容：还没迁到新 reply 的可聚焦控件，仍然给焦点
		if (!reply.WantsKeyboardFocus() && handledWidget->SupportsKeyboardFocus())
		{
			SetFocusedWidget(handledWidget);
		}
	}
	else
	{
		SetFocusedWidget(nullptr);
	}

	return reply;
}

FReply UIWindow::RouteMouseButtonUp(const FPointerEvent& event)
{
	TSharedPtr<SWidget> handledWidget;
	FReply reply = FReply::Unhandled();

	if (m_capturedWidget && m_capturedWidget->IsVisible())
	{
		reply = m_capturedWidget->OnMouseButtonUp(event);
		if (reply.IsHandled())
		{
			handledWidget = m_capturedWidget;
		}
	}
	else
	{
		reply = RouteMouseButtonUpRecursive(m_root, event, &handledWidget);
	}

	if (reply.IsHandled() && handledWidget)
	{
		ApplyReply(handledWidget, reply);
	}

	return reply;
}

FReply UIWindow::RouteMouseWheel(const FPointerEvent& event)
{
	TSharedPtr<SWidget> handledWidget;
	return RouteMouseWheelRecursive(m_root, event, &handledWidget);
}

FReply UIWindow::RouteKeyDown(const FKeyEvent& event)
{
	if (m_focusedWidget && m_focusedWidget->IsVisible())
	{
		const FReply reply = m_focusedWidget->OnKeyDown(event);
		if (reply.IsHandled())
		{
			return reply;
		}
	}

	if (m_root && m_root->IsVisible())
	{
		return m_root->OnKeyDown(event);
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

FReply UIWindow::RouteMouseMoveRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event, TSharedPtr<SWidget>* outHandledWidget)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SCompoundWidget:
	case SWidgetType::eType_Dialog:
	{
		auto compound = std::static_pointer_cast<SCompoundWidget>(widget);
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseMoveRecursive(compound->GetChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SPanel:
	case SWidgetType::eType_PopupLayer:
	{
		auto panel = std::static_pointer_cast<SPanel>(widget);
		if (panel)
		{
			const auto& children = panel->GetChildren();
			for (auto it = children.rbegin(); it != children.rend(); ++it)
			{
				const FReply reply = RouteMouseMoveRecursive(*it, event, outHandledWidget);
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
		{
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseMoveRecursive(scrollBox->GetChild(), event, outHandledWidget);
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
		{
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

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
		{
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseMoveRecursive(splitter->GetSecondChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseMoveRecursive(splitter->GetFirstChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	default:
		break;
	}

	const FReply selfReply = widget->OnMouseMove(event);
	if (selfReply.IsHandled())
	{
		if (outHandledWidget)
		{
			*outHandledWidget = widget;
		}
	}

	return selfReply;
}

FReply UIWindow::RouteMouseButtonDownRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event, TSharedPtr<SWidget>* outHandledWidget)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SCompoundWidget:
	case SWidgetType::eType_Dialog:
	{
		auto compound = std::static_pointer_cast<SCompoundWidget>(widget);
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(compound->GetChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SPanel:
	case SWidgetType::eType_PopupLayer:
	{
		auto panel = std::static_pointer_cast<SPanel>(widget);
		if (panel)
		{
			const auto& children = panel->GetChildren();
			for (auto it = children.rbegin(); it != children.rend(); ++it)
			{
				const FReply reply = RouteMouseButtonDownRecursive(*it, event, outHandledWidget);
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
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(scrollBox->GetChild(), event, outHandledWidget);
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
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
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
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(splitter->GetSecondChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseButtonDownRecursive(splitter->GetFirstChild(), event, outHandledWidget);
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
		if (outHandledWidget)
		{
			*outHandledWidget = widget;
		}
	}

	return selfReply;
}

FReply UIWindow::RouteMouseButtonUpRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event, TSharedPtr<SWidget>* outHandledWidget)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SCompoundWidget:
	case SWidgetType::eType_Dialog:
	{
		auto compound = std::static_pointer_cast<SCompoundWidget>(widget);
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(compound->GetChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SPanel:
	case SWidgetType::eType_PopupLayer:
	{
		auto panel = std::static_pointer_cast<SPanel>(widget);
		if (panel)
		{
			const auto& children = panel->GetChildren();
			for (auto it = children.rbegin(); it != children.rend(); ++it)
			{
				const FReply reply = RouteMouseButtonUpRecursive(*it, event, outHandledWidget);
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
		{
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(scrollBox->GetChild(), event, outHandledWidget);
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
		{
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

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
		{
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
			return selfReply;
		}

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(splitter->GetSecondChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseButtonUpRecursive(splitter->GetFirstChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		return selfReply;
	}

	default:
		break;
	}

	const FReply selfReply = widget->OnMouseButtonUp(event);
	if (selfReply.IsHandled())
	{
		if (outHandledWidget)
		{
			*outHandledWidget = widget;
		}
	}

	return selfReply;
}

FReply UIWindow::RouteMouseWheelRecursive(const TSharedPtr<SWidget>& widget, const FPointerEvent& event, TSharedPtr<SWidget>* outHandledWidget)
{
	if (!widget || !widget->IsVisible())
		return FReply::Unhandled();

	switch (widget->getType())
	{
	case SWidgetType::eType_SPanel:
	case SWidgetType::eType_PopupLayer:
	{
		SPanel* panel = static_cast<SPanel*>(widget.get());
		const auto& children = panel->GetChildren();
		for (auto it = children.rbegin(); it != children.rend(); ++it)
		{
			const FReply reply = RouteMouseWheelRecursive(*it, event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}
		break;
	}

	case SWidgetType::eType_SCompoundWidget:
	case SWidgetType::eType_Dialog:
	{
		SCompoundWidget* compound = static_cast<SCompoundWidget*>(widget.get());
		if (compound->GetChild())
		{
			const FReply reply = RouteMouseWheelRecursive(compound->GetChild(), event, outHandledWidget);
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

		if (scrollBox->GetChild())
		{
			const FReply reply = RouteMouseWheelRecursive(scrollBox->GetChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		const FReply selfReply = scrollBox->OnMouseWheel(event);
		if (selfReply.IsHandled())
		{
			if (outHandledWidget)
			{
				*outHandledWidget = widget;
			}
		}
		return selfReply;
	}

	case SWidgetType::eType_SSplitter:
	{
		SSplitter* splitter = static_cast<SSplitter*>(widget.get());

		if (!splitter->HitTest(event.screenPosition))
			return FReply::Unhandled();

		if (splitter->GetSecondChild())
		{
			const FReply reply = RouteMouseWheelRecursive(splitter->GetSecondChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		if (splitter->GetFirstChild())
		{
			const FReply reply = RouteMouseWheelRecursive(splitter->GetFirstChild(), event, outHandledWidget);
			if (reply.IsHandled())
				return reply;
		}

		break;
	}

	default:
		break;
	}

	const FReply selfReply = widget->OnMouseWheel(event);
	if (selfReply.IsHandled())
	{
		if (outHandledWidget)
		{
			*outHandledWidget = widget;
		}
	}

	return selfReply;
}

}