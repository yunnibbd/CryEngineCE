#pragma once

#include "Framework/SCompoundWidget.h"
#include "Widgets/SBorder.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/STextBlock.h"
#include "Core/UIStyle.h"

#include <algorithm>
#include <string>

namespace CryUI
{

class SDialog : public SCompoundWidget
{
public:
	SDialog()
	{
		RebuildLayout();
	}

	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_Dialog;
	}

	void SetTitle(const char* text)
	{
		m_titleText = text ? text : "";
		RebuildLayout();
	}

	void SetTitle(const std::string& text)
	{
		m_titleText = text;
		RebuildLayout();
	}

	const std::string& GetTitle() const
	{
		return m_titleText;
	}

	void SetContent(const TSharedPtr<SWidget>& content)
	{
		m_content = content;
		RebuildLayout();
	}

	TSharedPtr<SWidget> GetContent() const
	{
		return m_content;
	}

	void SetPadding(const FMargin& padding)
	{
		m_padding = padding;
		RebuildLayout();
	}

	const FMargin& GetPadding() const
	{
		return m_padding;
	}

	void SetTitlePadding(const FMargin& padding)
	{
		m_titlePadding = padding;
		RebuildLayout();
	}

	const FMargin& GetTitlePadding() const
	{
		return m_titlePadding;
	}

	void SetShowTitle(bool show)
	{
		m_showTitle = show;
		RebuildLayout();
	}

	bool GetShowTitle() const
	{
		return m_showTitle;
	}

	void SetDesiredSize(const FVector2f& size)
	{
		m_desiredSize = size;
	}

	FVector2f GetDesiredDialogSize() const
	{
		if (m_autoSizeToContent)
		{
			return ComputeAutoDesiredSize();
		}

		return m_desiredSize;
	}

	void SetBackgroundColor(const FColor& color)
	{
		m_backgroundColor = color;
		UpdateBorderStyle();
	}

	void SetBorderColor(const FColor& color)
	{
		m_borderColor = color;
		UpdateBorderStyle();
	}

	void SetTitleTextStyle(const FTextStyle& style)
	{
		m_titleTextStyle = style;
		RebuildLayout();
	}

	void SetBorderThickness(float thickness)
	{
		m_borderThickness = std::max(0.0f, thickness);
		UpdateBorderStyle();
	}

	void SetTitleBackgroundColor(const FColor& color)
	{
		m_titleBackgroundColor = color;
		RebuildLayout();
	}

	void ApplyStyle(const FBorderStyle& borderStyle, const FTextStyle& titleTextStyle)
	{
		m_backgroundColor = borderStyle.backgroundColor;
		m_borderColor = borderStyle.borderColor;
		m_borderThickness = borderStyle.borderThickness;
		m_padding = borderStyle.padding;
		m_titleTextStyle = titleTextStyle;
		RebuildLayout();
	}

	virtual void SetRenderOpacity(float opacity) override
	{
		SWidget::SetRenderOpacity(opacity);

		// 先把透明度直接下发到当前已知子树。
		// 更完整的透明度传递，后面建议补到 SCompoundWidget / SPanel 基类里。
		if (m_rootBorder)
		{
			m_rootBorder->SetRenderOpacity(opacity);
		}

		if (m_titleBorder)
		{
			m_titleBorder->SetRenderOpacity(opacity);
		}

		if (m_titleTextWidget)
		{
			m_titleTextWidget->SetRenderOpacity(opacity);
		}

		if (m_content)
		{
			m_content->SetRenderOpacity(opacity);
		}
	}

	virtual float GetRenderOpacity() const override
	{
		return SWidget::GetRenderOpacity();
	}

	virtual bool SupportsKeyboardFocus() const override
	{
		return true;
	}

	void SetAutoSizeToContent(bool enabled)
	{
		m_autoSizeToContent = enabled;
		RebuildLayout();
	}

	void SetMinDesiredSize(const FVector2f& size)
	{
		m_minDesiredSize = size;
	}

	void SetMaxAutoWidth(float width)
	{
		m_maxAutoWidth = std::max(0.0f, width);
		RebuildLayout();
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		const FVector2f rootDesired = m_rootBorder ? m_rootBorder->ComputeDesiredSize() : FVector2f(0.0f, 0.0f);

		if (m_autoSizeToContent)
		{
			const FVector2f autoSize = ComputeAutoDesiredSize();
			return FVector2f(
				std::max(autoSize.x, rootDesired.x),
				std::max(autoSize.y, rootDesired.y));
		}

		return FVector2f(
			std::max(m_desiredSize.x, rootDesired.x),
			std::max(m_desiredSize.y, rootDesired.y));
	}

	virtual void Arrange(const FGeometry& allottedGeometry) override
	{
		SWidget::Arrange(allottedGeometry);

		if (m_rootBorder)
		{
			m_rootBorder->Arrange(allottedGeometry);
		}
	}

	virtual void Tick(float deltaTime) override
	{
		if (m_rootBorder && m_rootBorder->IsVisible())
		{
			m_rootBorder->Tick(deltaTime);
		}
	}

	virtual FReply OnMouseMove(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		return FReply::Handled();
	}

	virtual FReply OnMouseButtonDown(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		return FReply::Handled().SetKeyboardFocus();
	}

	virtual FReply OnMouseButtonUp(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		return FReply::Handled();
	}

	virtual FReply OnMouseWheel(const FPointerEvent& event) override
	{
		if (!HitTest(event.screenPosition))
			return FReply::Unhandled();

		return FReply::Handled();
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		if (m_rootBorder && m_rootBorder->IsVisible())
		{
			m_rootBorder->Paint(drawList, layer);
		}
	}

private:
	void UpdateBorderStyle()
	{
		if (!m_rootBorder)
			return;

		FBorderStyle style;
		style.backgroundColor = m_backgroundColor;
		style.borderColor = m_borderColor;
		style.borderThickness = m_borderThickness;
		style.padding = m_padding;

		m_rootBorder->ApplyStyle(style);
		m_rootBorder->SetRenderOpacity(GetRenderOpacity());
	}

	void RebuildLayout()
	{
		auto contentBox = MakeShared<SVerticalBox>();

		m_titleTextWidget.reset();
		m_titleBorder.reset();

		if (m_showTitle)
		{
			m_titleTextWidget = MakeShared<STextBlock>();
			m_titleTextWidget->SetText(m_titleText.c_str());
			m_titleTextWidget->ApplyStyle(m_titleTextStyle);
			m_titleTextWidget->SetWrap(m_autoSizeToContent);
			m_titleTextWidget->SetMultiline(m_autoSizeToContent);
			m_titleTextWidget->SetUseEllipsis(!m_autoSizeToContent);
			m_titleTextWidget->SetClipTextToBounds(true);
			m_titleTextWidget->SetMaxDesiredWidth(GetMaxTitleTextWidthForAutoSize());
			m_titleTextWidget->SetRenderOpacity(GetRenderOpacity());

			m_titleBorder = MakeShared<SBorder>();
			{
				FBorderStyle titleStyle;
				titleStyle.backgroundColor = m_titleBackgroundColor;
				titleStyle.borderColor = FColor(0.0f, 0.0f, 0.0f, 0.0f);
				titleStyle.borderThickness = 0.0f;
				titleStyle.padding = m_titlePadding;
				m_titleBorder->ApplyStyle(titleStyle);
				m_titleBorder->SetRenderOpacity(GetRenderOpacity());
			}
			m_titleBorder->SetChild(m_titleTextWidget);

			contentBox->AddSlot(m_titleBorder, FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		}

		if (m_content)
		{
			m_content->SetRenderOpacity(GetRenderOpacity());
			contentBox->AddSlot(m_content, FMargin(0.0f));
		}

		if (!m_rootBorder)
		{
			m_rootBorder = MakeShared<SBorder>();
		}

		FBorderStyle rootStyle;
		rootStyle.backgroundColor = m_backgroundColor;
		rootStyle.borderColor = m_borderColor;
		rootStyle.borderThickness = m_borderThickness;
		rootStyle.padding = m_padding;
		m_rootBorder->ApplyStyle(rootStyle);
		m_rootBorder->SetRenderOpacity(GetRenderOpacity());
		m_rootBorder->SetChild(contentBox);

		SetChild(m_rootBorder);
	}

	float GetRootExtraX() const
	{
		const float borderInset = m_borderThickness;
		return borderInset * 2.0f + m_padding.left + m_padding.right;
	}

	float GetRootExtraY() const
	{
		const float borderInset = m_borderThickness;
		return borderInset * 2.0f + m_padding.top + m_padding.bottom;
	}

	float GetMaxTitleTextWidthForAutoSize() const
	{
		if (!m_autoSizeToContent || m_maxAutoWidth <= 0.0f)
		{
			return 0.0f;
		}

		const float maxInnerWidth = std::max(0.0f, m_maxAutoWidth - GetRootExtraX());
		return std::max(0.0f, maxInnerWidth - m_titlePadding.left - m_titlePadding.right);
	}

	FVector2f ComputeTitleSectionDesiredSize() const
	{
		if (!m_showTitle || m_titleText.empty())
		{
			return FVector2f(0.0f, 0.0f);
		}

		FUITextStyle style;
		style.fontName = m_titleTextStyle.fontName;
		style.fontSize = std::max(1.0f, m_titleTextStyle.fontSize);
		style.color = m_titleTextStyle.color;
		style.wrap = m_autoSizeToContent;
		style.multiline = m_autoSizeToContent;
		style.charWidthScale = std::max(0.1f, m_titleTextStyle.charWidthScale);
		style.proportional = m_titleTextStyle.proportional;

		const float wrapWidth = GetMaxTitleTextWidthForAutoSize();
		const FVector2f measured = CUIFontService::Get().MeasureText(
			m_titleText,
			style,
			wrapWidth);

		return FVector2f(
			measured.x + m_titlePadding.left + m_titlePadding.right,
			measured.y + m_titlePadding.top + m_titlePadding.bottom);
	}

	FVector2f ComputeAutoDesiredSize() const
	{
		const FVector2f contentSize = m_content ? m_content->ComputeDesiredSize() : FVector2f(0.0f, 0.0f);
		const FVector2f titleSize = ComputeTitleSectionDesiredSize();

		float width = std::max(titleSize.x, contentSize.x) + GetRootExtraX();
		if (m_maxAutoWidth > 0.0f)
		{
			width = std::min(width, m_maxAutoWidth);
		}
		width = std::max(width, m_minDesiredSize.x);

		float height = contentSize.y + GetRootExtraY();
		if (titleSize.y > 0.0f)
		{
			height += titleSize.y + 8.0f;
		}
		height = std::max(height, m_minDesiredSize.y);

		return FVector2f(width, height);
	}

private:
	std::string m_titleText = "Dialog";

	TSharedPtr<SWidget> m_content;
	TSharedPtr<SBorder> m_rootBorder;

	TSharedPtr<SBorder> m_titleBorder;
	TSharedPtr<STextBlock> m_titleTextWidget;

	bool m_showTitle = true;

	FVector2f m_desiredSize = FVector2f(360.0f, 220.0f);

	FMargin m_padding = FMargin(18.0f, 18.0f, 18.0f, 18.0f);
	FMargin m_titlePadding = FMargin(10.0f, 8.0f, 10.0f, 8.0f);

	float m_borderThickness = 1.0f;

	FColor m_backgroundColor = FColor(0.10f, 0.13f, 0.18f, 0.98f);
	FColor m_borderColor = FColor(0.30f, 0.42f, 0.58f, 1.0f);
	FColor m_titleBackgroundColor = FColor(0.14f, 0.19f, 0.26f, 0.98f);

	bool m_autoSizeToContent = false;
	FVector2f m_minDesiredSize = FVector2f(220.0f, 120.0f);
	float m_maxAutoWidth = 560.0f;

	FTextStyle m_titleTextStyle;
};

}