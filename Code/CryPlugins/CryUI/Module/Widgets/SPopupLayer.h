#pragma once

#include "Framework/SPanel.h"
#include "Widgets/SDialog.h"

#include <functional>
#include <cmath>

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
			m_popupVisibleTarget = false;
			m_popupPresented = false;
			m_animProgress = 0.0f;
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
		SetPopupVisible(false);
	}

	void SetPopupVisible(bool visible)
	{
		if (!m_popup)
		{
			m_popupVisibleTarget = false;
			m_popupPresented = false;
			m_animProgress = 0.0f;
			RebuildChildren();
			RefreshLayoutIfPossible();
			return;
		}

		const bool oldTarget = m_popupVisibleTarget;
		m_popupVisibleTarget = visible;

		if (visible)
		{
			// 进入打开动画
			if (!m_popupPresented)
			{
				m_popupPresented = true;
				RebuildChildren();
				RefreshLayoutIfPossible();
			}

			if (!oldTarget && m_onPopupOpened)
			{
				m_onPopupOpened();
			}
		}
		else
		{
			// 关闭时先不移除，等动画结束后再移除
			if (oldTarget && m_onPopupClosed)
			{
				m_onPopupClosed();
			}
		}
	}

	bool IsPopupVisible() const
	{
		return m_popupVisibleTarget && (m_popup != nullptr);
	}

	void TogglePopup()
	{
		SetPopupVisible(!IsPopupVisible());
	}

	// 这个表示是否仍然参与渲染/输入（含关闭动画过程）
	bool HasPopup() const
	{
		return m_popupPresented && m_popup != nullptr;
	}

	void SetDimColor(const FColor& color)
	{
		m_dimColor = color;
	}

	void SetDialogAlignment(const FVector2f& alignment)
	{
		m_dialogAlignment = alignment;
		RefreshLayoutIfPossible();
	}

	void SetDialogAnchor(const FVector2f& anchor)
	{
		m_dialogAnchor = anchor;
		RefreshLayoutIfPossible();
	}

	void SetDialogOffset(const FVector2f& offset)
	{
		m_dialogOffset = offset;
		RefreshLayoutIfPossible();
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

	// 动画速度：每秒推进多少进度
	void SetAnimationSpeed(float speed)
	{
		m_animSpeed = std::max(0.01f, speed);
	}

	float GetAnimationSpeed() const
	{
		return m_animSpeed;
	}

	// 打开时缩放起点，例如 0.92f
	void SetOpenScaleFrom(float scale)
	{
		m_openScaleFrom = std::max(0.1f, scale);
		RefreshLayoutIfPossible();
	}

	float GetOpenScaleFrom() const
	{
		return m_openScaleFrom;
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
			const FVector2f baseDialogSize = m_popup->GetDesiredDialogSize();
			const float scale = GetCurrentDialogScale();

			const FVector2f scaledDialogSize(
				baseDialogSize.x * scale,
				baseDialogSize.y * scale);

			const float anchorX = allottedGeometry.position.x + allottedGeometry.size.x * m_dialogAnchor.x;
			const float anchorY = allottedGeometry.position.y + allottedGeometry.size.y * m_dialogAnchor.y;

			const float dialogX = anchorX + m_dialogOffset.x - scaledDialogSize.x * m_dialogAlignment.x;
			const float dialogY = anchorY + m_dialogOffset.y - scaledDialogSize.y * m_dialogAlignment.y;

			m_popup->Arrange(FGeometry(
				FVector2f(dialogX, dialogY),
				scaledDialogSize));
		}
	}

	virtual void Tick(float deltaTime) override
	{
		if (m_baseContent && m_baseContent->IsVisible())
		{
			m_baseContent->Tick(deltaTime);
		}

		UpdateAnimation(deltaTime);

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

		if (IsPopupVisible())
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
			FColor dimColor = m_dimColor;
			dimColor.a *= m_animProgress;

			drawList.Add(FDrawElement::MakeBox(
				m_geometry.ToRect(),
				dimColor,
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
		if (m_geometry.size.x > 0.0f && m_geometry.size.y > 0.0f)
		{
			Arrange(m_geometry);
		}
	}

	void UpdateAnimation(float deltaTime)
	{
		const float target = m_popupVisibleTarget ? 1.0f : 0.0f;
		const float step = m_animSpeed * std::max(0.0f, deltaTime);

		if (m_animProgress < target)
		{
			m_animProgress = std::min(target, m_animProgress + step);
			RefreshLayoutIfPossible();
		}
		else if (m_animProgress > target)
		{
			m_animProgress = std::max(target, m_animProgress - step);
			RefreshLayoutIfPossible();
		}

		// 关闭动画结束后，真正从树里移除 popup
		if (!m_popupVisibleTarget && m_animProgress <= 0.0001f && m_popupPresented)
		{
			m_animProgress = 0.0f;
			m_popupPresented = false;
			RebuildChildren();
		}
	}

	float GetCurrentDialogScale() const
	{
		// ease out 一点点，比线性更顺
		const float t = std::max(0.0f, std::min(m_animProgress, 1.0f));
		const float eased = 1.0f - (1.0f - t) * (1.0f - t);
		return m_openScaleFrom + (1.0f - m_openScaleFrom) * eased;
	}

private:
	TSharedPtr<SWidget> m_baseContent;
	TSharedPtr<SDialog> m_popup;

	// target: 用户希望它是否显示
	bool m_popupVisibleTarget = false;

	// presented: 当前是否仍参与绘制/输入（包括关闭动画中）
	bool m_popupPresented = false;

	bool m_closeOnDimClick = false;
	bool m_toggleOnEscape = true;

	float m_animProgress = 0.0f;   // 0~1
	float m_animSpeed = 8.0f;      // 每秒推进速度
	float m_openScaleFrom = 0.92f; // 打开起始缩放

	FVector2f m_dialogAnchor = FVector2f(0.5f, 0.5f);
	FVector2f m_dialogAlignment = FVector2f(0.5f, 0.5f);
	FVector2f m_dialogOffset = FVector2f(0.0f, 0.0f);

	FColor m_dimColor = FColor(0.0f, 0.0f, 0.0f, 0.55f);

	FOnPopupClosed m_onPopupClosed;
	FOnPopupOpened m_onPopupOpened;
};

}