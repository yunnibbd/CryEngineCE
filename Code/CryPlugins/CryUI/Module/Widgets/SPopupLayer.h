#pragma once

#include "Framework/SPanel.h"
#include "Widgets/SDialog.h"

#include <functional>

namespace CryUI
{

class SPopupLayer : public SPanel
{
public:
	using FOnPopupClosed = std::function<void()>;
	using FOnPopupOpened = std::function<void()>;

	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_PopupLayer;
	}

	void SetBaseContent(const TSharedPtr<SWidget>& content)
	{
		m_baseContent = content;
		RebuildChildren();
		RefreshLayoutIfPossible();
	}

	TSharedPtr<SWidget> GetBaseContent() const
	{
		return m_baseContent;
	}

	void SetPopup(const TSharedPtr<SDialog>& dialog)
	{
		m_popup = dialog;

		if (!m_popup)
		{
			m_popupVisible = false;
		}

		RebuildChildren();
		RefreshLayoutIfPossible();
	}

	TSharedPtr<SDialog> GetPopup() const
	{
		return m_popup;
	}

	void ShowPopup(const TSharedPtr<SDialog>& dialog)
	{
		m_popup = dialog;
		SetPopupVisible(dialog != nullptr);
	}

	void ClosePopup()
	{
		const bool wasVisible = HasPopup();

		m_popupVisible = false;
		RebuildChildren();
		RefreshLayoutIfPossible();

		if (wasVisible && m_onPopupClosed)
		{
			m_onPopupClosed();
		}
	}

	void SetPopupVisible(bool visible)
	{
		if (!m_popup)
		{
			m_popupVisible = false;
			RebuildChildren();
			RefreshLayoutIfPossible();
			return;
		}

		const bool oldVisible = HasPopup();
		m_popupVisible = visible;

		RebuildChildren();
		RefreshLayoutIfPossible();

		const bool newVisible = HasPopup();

		if (!oldVisible && newVisible)
		{
			if (m_onPopupOpened)
			{
				m_onPopupOpened();
			}
		}
		else if (oldVisible && !newVisible)
		{
			if (m_onPopupClosed)
			{
				m_onPopupClosed();
			}
		}
	}

	bool IsPopupVisible() const
	{
		return m_popupVisible && (m_popup != nullptr);
	}

	void TogglePopup()
	{
		SetPopupVisible(!IsPopupVisible());
	}

	bool HasPopup() const
	{
		return m_popupVisible && m_popup != nullptr;
	}

	void SetDimColor(const FColor& color)
	{
		m_dimColor = color;
	}

	void SetDialogAlignment(const FVector2f& alignment)
	{
		m_dialogAlignment = alignment;
	}

	void SetDialogAnchor(const FVector2f& anchor)
	{
		m_dialogAnchor = anchor;
	}

	void SetDialogOffset(const FVector2f& offset)
	{
		m_dialogOffset = offset;
	}

	void SetCloseOnDimClick(bool closeOnClick)
	{
		m_closeOnDimClick = closeOnClick;
	}

	bool GetCloseOnDimClick() const
	{
		return m_closeOnDimClick;
	}

	void SetToggleOnEscape(bool toggleOnEscape)
	{
		m_toggleOnEscape = toggleOnEscape;
	}

	bool GetToggleOnEscape() const
	{
		return m_toggleOnEscape;
	}

	void SetOnPopupClosed(FOnPopupClosed callback)
	{
		m_onPopupClosed = std::move(callback);
	}

	void SetOnPopupOpened(FOnPopupOpened callback)
	{
		m_onPopupOpened = std::move(callback);
	}

	virtual bool SupportsKeyboardFocus() const override
	{
		return true;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		return m_baseContent ? m_baseContent->ComputeDesiredSize() : FVector2f(0.0f, 0.0f);
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		if (m_baseContent && m_baseContent->IsVisible())
		{
			m_baseContent->Arrange(allottedGeometry);
		}

		if (HasPopup())
		{
			const FVector2f dialogSize = m_popup->GetDesiredDialogSize();

			const float anchorX = allottedGeometry.position.x + allottedGeometry.size.x * m_dialogAnchor.x;
			const float anchorY = allottedGeometry.position.y + allottedGeometry.size.y * m_dialogAnchor.y;

			const float dialogX = anchorX + m_dialogOffset.x - dialogSize.x * m_dialogAlignment.x;
			const float dialogY = anchorY + m_dialogOffset.y - dialogSize.y * m_dialogAlignment.y;

			m_popup->Arrange(FGeometry(
				FVector2f(dialogX, dialogY),
				dialogSize));
		}
	}

	virtual void Tick(float deltaTime) override
	{
		if (m_baseContent && m_baseContent->IsVisible())
		{
			m_baseContent->Tick(deltaTime);
		}

		if (HasPopup() && m_popup->IsVisible())
		{
			m_popup->Tick(deltaTime);
		}
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		if (!HasPopup())
			return FReply::Unhandled();

		if (m_popup && m_popup->HitTest(event.screenPosition))
		{
			return FReply::Unhandled();
		}

		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HasPopup())
			return FReply::Unhandled();

		if (m_popup && m_popup->HitTest(event.screenPosition))
		{
			return FReply::Unhandled();
		}

		if (m_closeOnDimClick)
		{
			ClosePopup();
		}

		return FReply::Handled().SetKeyboardFocus();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		if (!HasPopup())
			return FReply::Unhandled();

		if (m_popup && m_popup->HitTest(event.screenPosition))
		{
			return FReply::Unhandled();
		}

		return FReply::Handled();
	}

	virtual FReply OnMouseWheel(const FPointerEvent& event) override
	{
		if (!HasPopup())
			return FReply::Unhandled();

		if (m_popup && m_popup->HitTest(event.screenPosition))
		{
			return FReply::Unhandled();
		}

		return FReply::Handled();
	}

	virtual FReply OnKeyDown(const FKeyEvent& event) override
	{
		if (event.key != EKeyCode::Escape)
		{
			return FReply::Unhandled();
		}

		if (!m_toggleOnEscape)
		{
			return FReply::Unhandled();
		}

		// 有 popup 就关闭，没有 popup 但存在 popup 对象就打开
		if (HasPopup())
		{
			ClosePopup();
			return FReply::Handled().SetKeyboardFocus();
		}

		if (m_popup)
		{
			SetPopupVisible(true);
			return FReply::Handled().SetKeyboardFocus();
		}

		return FReply::Unhandled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		if (m_baseContent && m_baseContent->IsVisible())
		{
			m_baseContent->Paint(drawList, layer);
		}

		if (HasPopup())
		{
			drawList.Add(FDrawElement::MakeBox(
				m_geometry.ToRect(),
				m_dimColor,
				layer + 100));

			if (m_popup && m_popup->IsVisible())
			{
				m_popup->Paint(drawList, layer + 110);
			}
		}
	}

private:
	void RebuildChildren()
	{
		m_children.clear();

		if (m_baseContent)
		{
			m_children.push_back(m_baseContent);
		}

		if (HasPopup())
		{
			m_children.push_back(m_popup);
		}
	}

	void RefreshLayoutIfPossible()
	{
		// 只有在已经被根窗口排过一次之后，geometry 才是有效的
		if (m_geometry.size.x > 0.0f && m_geometry.size.y > 0.0f)
		{
			Arrange(m_geometry);
		}
	}

private:
	TSharedPtr<SWidget> m_baseContent;
	TSharedPtr<SDialog> m_popup;

	bool m_popupVisible = false;
	bool m_closeOnDimClick = false;
	bool m_toggleOnEscape = true;

	FVector2f m_dialogAnchor = FVector2f(0.5f, 0.5f);
	FVector2f m_dialogAlignment = FVector2f(0.5f, 0.5f);
	FVector2f m_dialogOffset = FVector2f(0.0f, 0.0f);

	FColor m_dimColor = FColor(0.0f, 0.0f, 0.0f, 0.55f);

	FOnPopupClosed m_onPopupClosed;
	FOnPopupOpened m_onPopupOpened;
};

}