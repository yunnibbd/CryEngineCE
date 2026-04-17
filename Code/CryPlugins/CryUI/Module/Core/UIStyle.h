#pragma once

#include "UITypes.h"
#include <string>

namespace CryUI
{

struct FTextStyle
{
	FColor color = FColor(1.0f, 1.0f, 1.0f, 1.0f);
	float fontSize = 18.0f;

	std::string fontName;
	bool wrap = false;
	bool multiline = true;
	float charWidthScale = 1.0f;
	bool proportional = true;
};

struct FButtonStyle
{
	FColor normalColor = FColor(0.18f, 0.18f, 0.22f, 1.0f);
	FColor hoverColor = FColor(0.28f, 0.28f, 0.34f, 1.0f);
	FColor pressedColor = FColor(0.14f, 0.14f, 0.18f, 1.0f);

	FColor borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
	float borderThickness = 1.0f;

	FMargin padding = FMargin(8.0f, 4.0f, 8.0f, 4.0f);

	FTextStyle textStyle;
};

struct FBorderStyle
{
	FColor backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.95f);
	FColor borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);

	float borderThickness = 1.0f;
	FMargin padding = FMargin(8.0f);
};

struct FScrollBarStyle
{
	FColor trackColor = FColor(0.08f, 0.08f, 0.10f, 0.85f);
	FColor thumbColor = FColor(0.45f, 0.45f, 0.52f, 0.95f);
	FColor thumbHoverColor = FColor(0.65f, 0.65f, 0.75f, 1.0f);

	float width = 10.0f;
	float padding = 3.0f;
	float minThumbHeight = 24.0f;
};

struct FCheckBoxStyle
{
	FColor boxNormalColor = FColor(0.14f, 0.14f, 0.18f, 1.0f);
	FColor boxHoverColor = FColor(0.20f, 0.20f, 0.26f, 1.0f);
	FColor boxPressedColor = FColor(0.10f, 0.10f, 0.14f, 1.0f);
	FColor boxCheckedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);

	FColor borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
	FColor focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
	FColor markColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	float borderThickness = 1.0f;
	float boxSize = 18.0f;
	float spacing = 8.0f;

	FTextStyle textStyle;
};

struct FSliderStyle
{
	FColor trackColor = FColor(0.12f, 0.12f, 0.15f, 1.0f);
	FColor fillColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
	FColor thumbColor = FColor(0.75f, 0.75f, 0.80f, 1.0f);
	FColor thumbHoverColor = FColor(0.90f, 0.90f, 0.95f, 1.0f);
	FColor thumbPressedColor = FColor(0.60f, 0.78f, 1.0f, 1.0f);

	FColor borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
	FColor focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	float trackHeight = 6.0f;
	float thumbWidth = 12.0f;
	float thumbHeight = 18.0f;
	float borderThickness = 1.0f;
};

struct FTabButtonStyle
{
	FColor normalColor = FColor(0.16f, 0.16f, 0.20f, 1.0f);
	FColor hoverColor = FColor(0.22f, 0.22f, 0.28f, 1.0f);
	FColor pressedColor = FColor(0.12f, 0.12f, 0.16f, 1.0f);
	FColor selectedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);

	FColor borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
	FColor focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	float borderThickness = 1.0f;
	FMargin padding = FMargin(12.0f, 6.0f, 12.0f, 6.0f);

	FTextStyle textStyle;
};

struct FTabBarStyle
{
	FColor headerBackgroundColor = FColor(0.10f, 0.10f, 0.12f, 1.0f);
	FColor contentBackgroundColor = FColor(0.08f, 0.08f, 0.10f, 0.95f);
	FColor borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);

	float borderThickness = 1.0f;
	float tabSpacing = 4.0f;
	float headerHeight = 32.0f;

	FMargin contentPadding = FMargin(8.0f);
};

struct FSplitterStyle
{
	FColor handleColor = FColor(0.18f, 0.18f, 0.22f, 1.0f);
	FColor handleHoverColor = FColor(0.28f, 0.28f, 0.34f, 1.0f);
	FColor handlePressedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);

	float handleThickness = 6.0f;
	float handleHitExtend = 3.0f;
};

struct FListViewStyle
{
	FColor backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.96f);
	FColor rowColor = FColor(0.14f, 0.14f, 0.18f, 0.95f);
	FColor rowHoverColor = FColor(0.20f, 0.20f, 0.26f, 0.95f);
	FColor rowSelectedColor = FColor(0.20f, 0.45f, 0.95f, 0.95f);

	FColor borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
	FColor focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	FColor textColor = FColor(0.92f, 0.92f, 0.95f, 1.0f);
	FColor selectedTextColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	std::string fontName;
	float fontSize = 18.0f;
	bool wrapText = false;
	bool multilineText = false;
	float charWidthScale = 1.0f;
	bool proportional = true;

	float borderThickness = 1.0f;
	float rowHeight = 28.0f;
	float itemPaddingX = 8.0f;
	float itemPaddingY = 4.0f;
	float wheelScrollAmount = 36.0f;
};

struct FTreeViewStyle
{
	FColor backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.96f);
	FColor rowColor = FColor(0.14f, 0.14f, 0.18f, 0.95f);
	FColor rowHoverColor = FColor(0.20f, 0.20f, 0.26f, 0.95f);
	FColor rowSelectedColor = FColor(0.20f, 0.45f, 0.95f, 0.95f);

	FColor borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
	FColor focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

	FColor textColor = FColor(0.92f, 0.92f, 0.95f, 1.0f);
	FColor selectedTextColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	std::string fontName;
	float fontSize = 18.0f;
	bool wrapText = false;
	bool multilineText = false;
	float charWidthScale = 1.0f;
	bool proportional = true;

	FColor expanderColor = FColor(0.78f, 0.78f, 0.84f, 1.0f);
	FColor expanderHoverColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

	FColor folderIconColor = FColor(0.92f, 0.72f, 0.22f, 1.0f);
	FColor fileIconColor = FColor(0.55f, 0.70f, 0.95f, 1.0f);

	FColor actionButtonColor = FColor(0.22f, 0.22f, 0.28f, 1.0f);
	FColor actionButtonHoverColor = FColor(0.30f, 0.30f, 0.38f, 1.0f);
	FColor actionButtonActiveColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
	FColor actionButtonInactiveColor = FColor(0.35f, 0.35f, 0.40f, 1.0f);

	float borderThickness = 1.0f;
	float rowHeight = 28.0f;
	float indentWidth = 16.0f;
	float expanderSize = 10.0f;

	float iconSize = 12.0f;

	float itemPaddingX = 8.0f;
	float itemPaddingY = 4.0f;

	float actionButtonSize = 14.0f;
	float actionButtonSpacing = 4.0f;
	float rightPadding = 8.0f;

	float wheelScrollAmount = 36.0f;
};

struct FUITheme
{
	FTextStyle text;
	FButtonStyle button;
	FBorderStyle panelBorder;
	FScrollBarStyle scrollBar;
	FCheckBoxStyle checkBox;
	FSliderStyle slider;
	FTabButtonStyle tabButton;
	FTabBarStyle tabBar;
	FSplitterStyle splitter;
	FListViewStyle listView;
	FTreeViewStyle treeView;

	static FUITheme MakeDarkTheme()
	{
		FUITheme theme;

		theme.text.color = FColor(0.92f, 0.92f, 0.95f, 1.0f);
		theme.text.fontSize = 18.0f;

		theme.button.normalColor = FColor(0.18f, 0.18f, 0.22f, 1.0f);
		theme.button.hoverColor = FColor(0.24f, 0.24f, 0.30f, 1.0f);
		theme.button.pressedColor = FColor(0.12f, 0.12f, 0.16f, 1.0f);
		theme.button.borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
		theme.button.borderThickness = 1.0f;
		theme.button.padding = FMargin(10.0f, 6.0f, 10.0f, 6.0f);
		theme.button.textStyle = theme.text;

		theme.panelBorder.backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.96f);
		theme.panelBorder.borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
		theme.panelBorder.borderThickness = 1.0f;
		theme.panelBorder.padding = FMargin(12.0f);

		theme.scrollBar.trackColor = FColor(0.08f, 0.08f, 0.10f, 0.85f);
		theme.scrollBar.thumbColor = FColor(0.45f, 0.45f, 0.52f, 0.95f);
		theme.scrollBar.thumbHoverColor = FColor(0.65f, 0.65f, 0.75f, 1.0f);
		theme.scrollBar.width = 10.0f;
		theme.scrollBar.padding = 3.0f;
		theme.scrollBar.minThumbHeight = 24.0f;

		theme.checkBox.boxNormalColor = FColor(0.14f, 0.14f, 0.18f, 1.0f);
		theme.checkBox.boxHoverColor = FColor(0.20f, 0.20f, 0.26f, 1.0f);
		theme.checkBox.boxPressedColor = FColor(0.10f, 0.10f, 0.14f, 1.0f);
		theme.checkBox.boxCheckedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
		theme.checkBox.borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
		theme.checkBox.focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
		theme.checkBox.markColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);
		theme.checkBox.borderThickness = 1.0f;
		theme.checkBox.boxSize = 18.0f;
		theme.checkBox.spacing = 8.0f;
		theme.checkBox.textStyle = theme.text;

		theme.slider.trackColor = FColor(0.12f, 0.12f, 0.15f, 1.0f);
		theme.slider.fillColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
		theme.slider.thumbColor = FColor(0.75f, 0.75f, 0.80f, 1.0f);
		theme.slider.thumbHoverColor = FColor(0.90f, 0.90f, 0.95f, 1.0f);
		theme.slider.thumbPressedColor = FColor(0.60f, 0.78f, 1.0f, 1.0f);
		theme.slider.borderColor = FColor(0.36f, 0.36f, 0.44f, 1.0f);
		theme.slider.focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
		theme.slider.trackHeight = 6.0f;
		theme.slider.thumbWidth = 12.0f;
		theme.slider.thumbHeight = 18.0f;
		theme.slider.borderThickness = 1.0f;

		theme.tabButton.normalColor = FColor(0.16f, 0.16f, 0.20f, 1.0f);
		theme.tabButton.hoverColor = FColor(0.22f, 0.22f, 0.28f, 1.0f);
		theme.tabButton.pressedColor = FColor(0.12f, 0.12f, 0.16f, 1.0f);
		theme.tabButton.selectedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
		theme.tabButton.borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
		theme.tabButton.focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
		theme.tabButton.borderThickness = 1.0f;
		theme.tabButton.padding = FMargin(12.0f, 6.0f, 12.0f, 6.0f);
		theme.tabButton.textStyle = theme.text;

		theme.tabBar.headerBackgroundColor = FColor(0.10f, 0.10f, 0.12f, 1.0f);
		theme.tabBar.contentBackgroundColor = FColor(0.08f, 0.08f, 0.10f, 0.95f);
		theme.tabBar.borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
		theme.tabBar.borderThickness = 1.0f;
		theme.tabBar.tabSpacing = 4.0f;
		theme.tabBar.headerHeight = 32.0f;
		theme.tabBar.contentPadding = FMargin(8.0f);

		theme.splitter.handleColor = FColor(0.18f, 0.18f, 0.22f, 1.0f);
		theme.splitter.handleHoverColor = FColor(0.28f, 0.28f, 0.34f, 1.0f);
		theme.splitter.handlePressedColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
		theme.splitter.handleThickness = 6.0f;
		theme.splitter.handleHitExtend = 3.0f;

		theme.listView.backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.96f);
		theme.listView.rowColor = FColor(0.14f, 0.14f, 0.18f, 0.95f);
		theme.listView.rowHoverColor = FColor(0.20f, 0.20f, 0.26f, 0.95f);
		theme.listView.rowSelectedColor = FColor(0.20f, 0.45f, 0.95f, 0.95f);
		theme.listView.borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
		theme.listView.focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);
		theme.listView.textColor = FColor(0.92f, 0.92f, 0.95f, 1.0f);
		theme.listView.selectedTextColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);
		theme.listView.borderThickness = 1.0f;
		theme.listView.rowHeight = 28.0f;
		theme.listView.itemPaddingX = 8.0f;
		theme.listView.itemPaddingY = 4.0f;
		theme.listView.wheelScrollAmount = 36.0f;

		theme.treeView.backgroundColor = FColor(0.10f, 0.10f, 0.12f, 0.96f);
		theme.treeView.rowColor = FColor(0.14f, 0.14f, 0.18f, 0.95f);
		theme.treeView.rowHoverColor = FColor(0.20f, 0.20f, 0.26f, 0.95f);
		theme.treeView.rowSelectedColor = FColor(0.20f, 0.45f, 0.95f, 0.95f);

		theme.treeView.borderColor = FColor(0.35f, 0.35f, 0.42f, 1.0f);
		theme.treeView.focusedBorderColor = FColor(0.30f, 0.55f, 1.0f, 1.0f);

		theme.treeView.textColor = FColor(0.92f, 0.92f, 0.95f, 1.0f);
		theme.treeView.selectedTextColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

		theme.treeView.expanderColor = FColor(0.78f, 0.78f, 0.84f, 1.0f);
		theme.treeView.expanderHoverColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);

		theme.treeView.folderIconColor = FColor(0.92f, 0.72f, 0.22f, 1.0f);
		theme.treeView.fileIconColor = FColor(0.55f, 0.70f, 0.95f, 1.0f);

		theme.treeView.actionButtonColor = FColor(0.22f, 0.22f, 0.28f, 1.0f);
		theme.treeView.actionButtonHoverColor = FColor(0.30f, 0.30f, 0.38f, 1.0f);
		theme.treeView.actionButtonActiveColor = FColor(0.20f, 0.45f, 0.95f, 1.0f);
		theme.treeView.actionButtonInactiveColor = FColor(0.35f, 0.35f, 0.40f, 1.0f);

		theme.treeView.borderThickness = 1.0f;
		theme.treeView.rowHeight = 28.0f;
		theme.treeView.indentWidth = 16.0f;
		theme.treeView.expanderSize = 10.0f;
		theme.treeView.iconSize = 12.0f;
		theme.treeView.itemPaddingX = 8.0f;
		theme.treeView.itemPaddingY = 4.0f;
		theme.treeView.actionButtonSize = 14.0f;
		theme.treeView.actionButtonSpacing = 4.0f;
		theme.treeView.rightPadding = 8.0f;
		theme.treeView.wheelScrollAmount = 36.0f;

		return theme;
	}
};

class FUIStyleRegistry
{
public:
	static FUIStyleRegistry& Get()
	{
		static FUIStyleRegistry s_instance;
		return s_instance;
	}

	void SetTheme(const FUITheme& theme)
	{
		m_theme = theme;
	}

	const FUITheme& GetTheme() const
	{
		return m_theme;
	}

private:
	FUIStyleRegistry()
		: m_theme(FUITheme::MakeDarkTheme())
	{
	}

private:
	FUITheme m_theme;
};

}