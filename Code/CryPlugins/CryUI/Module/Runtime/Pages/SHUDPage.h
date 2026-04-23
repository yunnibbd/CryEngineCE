#pragma once

#include "Framework/SCompoundWidget.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBorder.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SHorizontalBox.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Widgets/SProgressBar.h"
#include "Widgets/SCheckBox.h"
#include "Widgets/SSlider.h"
#include "Widgets/SEditableText.h"
#include "Widgets/SListView.h"
#include "Widgets/STreeView.h"
#include "Widgets/SSplitter.h"
#include "Widgets/SScrollBox.h"
#include "Widgets/SImage.h"
#include "Widgets/STabBar.h"

#include "Core/UIStyle.h"
#include "Runtime/ScreenLayoutManager.h"

#include "Runtime/Assets/UIPageContext.h"
#include "Runtime/Assets/UIPageInstance.h"
#include "Runtime/Assets/UIPageServices.h"
#include "Runtime/Assets/QuestPanelContract.h"

#include <CryRenderer/IRenderer.h>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace CryUI
{

class SHUDPage : public SCompoundWidget
{
public:
	SHUDPage()
	{
		BuildUI();
	}

	virtual const SWidgetType getType() const override
	{
		return SWidgetType::eType_SCompoundWidget;
	}

	virtual void Tick(float deltaTime) override
	{
		SCompoundWidget::Tick(deltaTime);
		m_questPanelPage.Tick(deltaTime);
	}

	void SetPageContext(const FUIPageContext& context)
	{
		m_pageContext = context;
		BuildUI();
	}

	void ApplyScreenMetrics(const FCryUIScreenMetrics& metrics)
	{
		m_screenMetrics = metrics;
		BuildUI();
	}

	void SetHealth(float current, float max)
	{
		m_healthCurrent = current;
		m_healthMax = std::max(1.0f, max);

		if (m_hpBar)
		{
			m_hpBar->SetPercent(std::max(0.0f, std::min(current / m_healthMax, 1.0f)));
		}

		if (m_hpValueText)
		{
			char buffer[64];
			std::snprintf(buffer, sizeof(buffer), "%.0f / %.0f", current, m_healthMax);
			m_hpValueText->SetText(buffer);
		}

		if (m_hudSummaryText)
		{
			char buffer[128];
			std::snprintf(buffer, sizeof(buffer), "HUD Runtime Data  HP %.0f / %.0f   MP %.0f / %.0f", current, m_healthMax, m_manaCurrent, m_manaMax);
			m_hudSummaryText->SetText(buffer);
		}
	}

	void SetMana(float current, float max)
	{
		m_manaCurrent = current;
		m_manaMax = std::max(1.0f, max);

		if (m_mpBar)
		{
			m_mpBar->SetPercent(std::max(0.0f, std::min(current / m_manaMax, 1.0f)));
		}

		if (m_mpValueText)
		{
			char buffer[64];
			std::snprintf(buffer, sizeof(buffer), "%.0f / %.0f", current, m_manaMax);
			m_mpValueText->SetText(buffer);
		}

		if (m_hudSummaryText)
		{
			char buffer[128];
			std::snprintf(buffer, sizeof(buffer), "HUD Runtime Data  HP %.0f / %.0f   MP %.0f / %.0f", m_healthCurrent, m_healthMax, current, m_manaMax);
			m_hudSummaryText->SetText(buffer);
		}
	}

	void SetQuestText(const std::string& text)
	{
		m_questTextValue = text;
		UpdateQuestPanelTextBinding();

		if (m_pagesPreviewText)
		{
			m_pagesPreviewText->SetText(m_questTextValue.empty() ? "No active quest" : m_questTextValue);
		}
	}

	void SetHintText(const std::string& text)
	{
		m_hintTextValue = text;

		if (m_hintText)
		{
			m_hintText->SetText(m_hintTextValue.empty()
				? "ESC opens Pause Menu dialog host demo"
				: m_hintTextValue);
		}

		if (m_feedbackText)
		{
			m_feedbackText->SetText(m_hintTextValue.empty()
				? "Interact with widgets in the current tab to see feedback here."
				: m_hintTextValue);
		}
	}

	TSharedPtr<SCanvas> GetRootCanvas() const
	{
		return m_rootCanvas;
	}

private:
	TSharedPtr<STextBlock> MakeLabel(
		const std::string& text,
		float fontSize = 18.0f,
		const FColor& color = FColor(1.0f, 1.0f, 1.0f, 1.0f))
	{
		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

		auto t = MakeShared<STextBlock>();
		t->ApplyStyle(theme.text);
		t->SetText(text);
		t->SetFontSize(fontSize);
		t->SetColor(color);
		return t;
	}

	TSharedPtr<STextBlock> MakeParagraph(const std::string& text, float maxWidth = 760.0f)
	{
		auto t = MakeLabel(text, 17.0f, FColor(1.0f, 1.0f, 1.0f, 1.0f));
		t->SetWrap(true);
		t->SetMultiline(true);
		t->SetMaxDesiredWidth(maxWidth);
		t->SetClipTextToBounds(false);
		return t;
	}

	TSharedPtr<SBorder> MakeCard(const TSharedPtr<SWidget>& child, const FMargin& padding = FMargin(14.0f))
	{
		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

		auto b = MakeShared<SBorder>();
		b->ApplyStyle(theme.panelBorder);
		b->SetPadding(padding);
		b->SetChild(child);
		return b;
	}

	TSharedPtr<SWidget> MakeSectionCard(
		const std::string& title,
		const std::string& desc,
		const TSharedPtr<SWidget>& body)
	{
		auto col = MakeShared<SVerticalBox>();
		col->AddSlot(MakeLabel(title, 21.0f), FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		col->AddSlot(MakeParagraph(desc, 760.0f), FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		col->AddSlot(body, FMargin(0.0f));
		return MakeCard(col, FMargin(16.0f));
	}

	std::shared_ptr<STreeView::STreeNode> MakeTreeNode(const std::string& label, bool folder = false)
	{
		auto node = std::make_shared<STreeView::STreeNode>();
		node->label = label;
		node->isFolder = folder;
		node->expanded = true;
		node->visible = true;
		node->locked = false;
		return node;
	}

	void UpdateQuestPanelTextBinding()
	{
		if (!m_questPanelPage.IsValid())
		{
			return;
		}

		m_questPanelPage.SetPresenterString(kQuestPanelField_QuestText, m_questTextValue);
	}

	TSharedPtr<SWidget> BuildHudTab()
	{
		auto root = MakeShared<SVerticalBox>();

		m_hudSummaryText = MakeLabel("HUD Runtime Data  HP 72 / 100   MP 40 / 70", 17.0f);
		root->AddSlot(MakeSectionCard(
			"HUD Overview",
			"This tab demonstrates runtime HUD composition with text, progress bars, status readouts, and action buttons.",
			m_hudSummaryText), FMargin(0.0f, 0.0f, 0.0f, 12.0f));

		auto hpLabel = MakeLabel("HP", 18.0f);
		m_hpBar = MakeShared<SProgressBar>();
		m_hpBar->SetDesiredSize(FVector2f(260.0f, 20.0f));
		m_hpBar->SetPercent(std::max(0.0f, std::min(m_healthCurrent / std::max(1.0f, m_healthMax), 1.0f)));
		m_hpBar->SetFillColor(FColor(0.88f, 0.30f, 0.30f, 1.0f));
		m_hpBar->SetBackgroundColor(FColor(0.18f, 0.10f, 0.12f, 0.95f));
		m_hpBar->SetBorderColor(FColor(0.42f, 0.22f, 0.24f, 1.0f));

		m_hpValueText = MakeLabel("72 / 100", 18.0f);

		auto hpRow = MakeShared<SHorizontalBox>();
		hpRow->AddSlot(hpLabel, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		hpRow->AddSlot(m_hpBar, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		hpRow->AddSlot(m_hpValueText, FMargin(0.0f), EHorizontalBoxSizeRule::Auto);

		auto mpLabel = MakeLabel("MP", 18.0f);
		m_mpBar = MakeShared<SProgressBar>();
		m_mpBar->SetDesiredSize(FVector2f(260.0f, 20.0f));
		m_mpBar->SetPercent(std::max(0.0f, std::min(m_manaCurrent / std::max(1.0f, m_manaMax), 1.0f)));
		m_mpBar->SetFillColor(FColor(0.28f, 0.60f, 1.0f, 1.0f));
		m_mpBar->SetBackgroundColor(FColor(0.10f, 0.14f, 0.20f, 0.95f));
		m_mpBar->SetBorderColor(FColor(0.24f, 0.40f, 0.62f, 1.0f));

		m_mpValueText = MakeLabel("40 / 70", 18.0f);

		auto mpRow = MakeShared<SHorizontalBox>();
		mpRow->AddSlot(mpLabel, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		mpRow->AddSlot(m_mpBar, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		mpRow->AddSlot(m_mpValueText, FMargin(0.0f), EHorizontalBoxSizeRule::Auto);

		auto hudBox = MakeShared<SVerticalBox>();
		hudBox->AddSlot(hpRow, FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		hudBox->AddSlot(mpRow, FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		hudBox->AddSlot(MakeLabel("Player  Lv.12   Stamina 84%   Combat Ready", 17.0f), FMargin(0.0f));

		root->AddSlot(MakeSectionCard(
			"Progress Bars + Text",
			"SProgressBar combined with STextBlock for a classic HUD status panel.",
			hudBox), FMargin(0.0f, 0.0f, 0.0f, 12.0f));

		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();
		auto skillRow = MakeShared<SHorizontalBox>();

		for (int i = 0; i < 5; ++i)
		{
			char buffer[32];
			std::snprintf(buffer, sizeof(buffer), "Skill %d", i + 1);

			auto btn = MakeShared<SButton>();
			btn->ApplyStyle(theme.button);
			btn->SetChild(MakeLabel(buffer, 18.0f));
			btn->SetOnClicked([this, i]()
				{
					char msg[64];
					std::snprintf(msg, sizeof(msg), "Clicked skill slot: %d", i + 1);
					SetHintText(msg);
				});

			skillRow->AddSlot(btn, FMargin(0.0f, 0.0f, 8.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		}

		root->AddSlot(MakeSectionCard(
			"Action Bar",
			"A row of action buttons, useful as an RPG / action HUD skill bar.",
			skillRow), FMargin(0.0f));

		auto scroller = MakeShared<SScrollBox>();
		scroller->ApplyStyle(FUIStyleRegistry::Get().GetTheme().scrollBar);
		scroller->SetChild(root);
		return scroller;
	}

	TSharedPtr<SWidget> BuildButtonsTab()
	{
		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

		auto row = MakeShared<SHorizontalBox>();

		auto primary = MakeShared<SButton>();
		primary->ApplyStyle(theme.button);
		primary->SetChild(MakeLabel("Primary", 18.0f));
		primary->SetOnClicked([this]() { SetHintText("Primary button clicked"); });

		auto secondary = MakeShared<SButton>();
		secondary->ApplyStyle(theme.button);
		secondary->SetChild(MakeLabel("Secondary", 18.0f));
		secondary->SetOnClicked([this]() { SetHintText("Secondary button clicked"); });

		auto confirm = MakeShared<SButton>();
		confirm->ApplyStyle(theme.button);
		confirm->SetChild(MakeLabel("Confirm", 18.0f));
		confirm->SetOnClicked([this]() { SetHintText("Confirm button clicked"); });

		row->AddSlot(primary, FMargin(0.0f, 0.0f, 8.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		row->AddSlot(secondary, FMargin(0.0f, 0.0f, 8.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		row->AddSlot(confirm, FMargin(0.0f), EHorizontalBoxSizeRule::Auto);

		auto root = MakeShared<SVerticalBox>();
		root->AddSlot(MakeSectionCard(
			"SButton",
			"Standard runtime button widgets. Hover, press, focus, and click callbacks are all active.",
			row), FMargin(0.0f, 0.0f, 0.0f, 12.0f));

		auto twoCol = MakeShared<SHorizontalBox>();

		auto leftDesc = MakeParagraph(
			"Buttons are useful for menus, action bars, confirmation dialogs, and tab/category navigation.",
			320.0f);

		auto rightDesc = MakeParagraph(
			"Current demo keeps them in a simple game-style visual theme, not editor-style chrome.",
			320.0f);

		twoCol->AddSlot(leftDesc, FMargin(0.0f, 0.0f, 16.0f, 0.0f), EHorizontalBoxSizeRule::Fill, 1.0f);
		twoCol->AddSlot(rightDesc, FMargin(0.0f), EHorizontalBoxSizeRule::Fill, 1.0f);

		root->AddSlot(MakeSectionCard(
			"Usage Notes",
			"These labels are here to make each tab feel like a component reference page, not just a visual gallery.",
			twoCol), FMargin(0.0f));

		auto scroller = MakeShared<SScrollBox>();
		scroller->ApplyStyle(FUIStyleRegistry::Get().GetTheme().scrollBar);
		scroller->SetChild(root);
		return scroller;
	}

	TSharedPtr<SWidget> BuildFormsTab()
	{
		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

		auto form = MakeShared<SVerticalBox>();

		auto checkboxA = MakeShared<SCheckBox>();
		checkboxA->ApplyStyle(theme.checkBox);
		checkboxA->SetChecked(true);
		checkboxA->SetChild(MakeLabel("Fullscreen", 18.0f));
		checkboxA->SetOnCheckStateChanged([this](bool checked)
			{
				SetHintText(checked ? "Fullscreen enabled" : "Fullscreen disabled");
			});

		auto checkboxB = MakeShared<SCheckBox>();
		checkboxB->ApplyStyle(theme.checkBox);
		checkboxB->SetChecked(false);
		checkboxB->SetChild(MakeLabel("Enable Bloom", 18.0f));
		checkboxB->SetOnCheckStateChanged([this](bool checked)
			{
				SetHintText(checked ? "Bloom enabled" : "Bloom disabled");
			});

		auto gammaText = MakeLabel("Gamma: 55", 18.0f);
		auto gammaSlider = MakeShared<SSlider>();
		gammaSlider->ApplyStyle(theme.slider);
		gammaSlider->SetRange(0.0f, 100.0f);
		gammaSlider->SetValue(55.0f);
		gammaSlider->SetOnValueChanged([this, gammaText](float value)
			{
				char buffer[64];
				std::snprintf(buffer, sizeof(buffer), "Gamma: %.0f", value);
				gammaText->SetText(buffer);
				SetHintText(buffer);
			});

		auto editable = MakeShared<SEditableText>();
		editable->SetFontSize(18.0f);
		editable->SetText("CryUI Player");
		editable->SetPlaceholderText("Enter player name...");
		editable->SetOnTextChanged([this](const std::string& value)
			{
				SetHintText(std::string("Player Name: ") + value);
			});

		form->AddSlot(checkboxA, FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		form->AddSlot(checkboxB, FMargin(0.0f, 0.0f, 0.0f, 14.0f));
		form->AddSlot(gammaText, FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		form->AddSlot(gammaSlider, FMargin(0.0f, 0.0f, 0.0f, 14.0f));
		form->AddSlot(MakeLabel("EditableText", 18.0f), FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		form->AddSlot(editable, FMargin(0.0f));

		auto root = MakeShared<SVerticalBox>();
		root->AddSlot(MakeSectionCard(
			"CheckBox / Slider / EditableText",
			"This tab focuses on interactive settings-style controls and text input.",
			form), FMargin(0.0f));

		auto scroller = MakeShared<SScrollBox>();
		scroller->ApplyStyle(FUIStyleRegistry::Get().GetTheme().scrollBar);
		scroller->SetChild(root);
		return scroller;
	}

	TSharedPtr<SWidget> BuildDataTab()
	{
		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

		auto listView = MakeShared<SListView>();
		listView->ApplyStyle(theme.listView);
		listView->SetItems({
			"Graphics",
			"Audio",
			"Gameplay",
			"HUD",
			"Controls",
			"Language",
			"Accessibility",
			"Save Data"
			});
		listView->SetOnSelectionChanged([this](int index, const std::string& item)
			{
				char buffer[128];
				std::snprintf(buffer, sizeof(buffer), "List selected [%d]: %s", index, item.c_str());
				SetHintText(buffer);
			});
		listView->SetOnItemDoubleClicked([this](int index, const std::string& item)
			{
				char buffer[128];
				std::snprintf(buffer, sizeof(buffer), "List double-click [%d]: %s", index, item.c_str());
				SetHintText(buffer);
			});

		auto rootNode = MakeTreeNode("UI", true);
		auto hudNode = MakeTreeNode("HUD", true);
		hudNode->children.push_back(MakeTreeNode("Health Bar"));
		hudNode->children.push_back(MakeTreeNode("Mana Bar"));
		hudNode->children.push_back(MakeTreeNode("Action Bar"));

		auto menuNode = MakeTreeNode("Menus", true);
		menuNode->children.push_back(MakeTreeNode("Pause Menu"));
		menuNode->children.push_back(MakeTreeNode("Settings"));
		menuNode->children.push_back(MakeTreeNode("Quest Panel"));

		rootNode->children.push_back(hudNode);
		rootNode->children.push_back(menuNode);

		auto treeView = MakeShared<STreeView>();
		treeView->ApplyStyle(theme.treeView);
		treeView->SetRoots({ rootNode });
		treeView->SetOnSelectionChanged([this](const std::shared_ptr<STreeView::STreeNode>& node)
			{
				if (node)
				{
					SetHintText(std::string("Tree selected: ") + node->label);
				}
			});
		treeView->SetOnVisibilityChanged([this](const std::shared_ptr<STreeView::STreeNode>& node, bool visible)
			{
				if (node)
				{
					SetHintText(std::string("Visibility: ") + node->label + (visible ? " visible" : " hidden"));
				}
			});
		treeView->SetOnLockedChanged([this](const std::shared_ptr<STreeView::STreeNode>& node, bool locked)
			{
				if (node)
				{
					SetHintText(std::string("Lock: ") + node->label + (locked ? " locked" : " unlocked"));
				}
			});

		auto leftCol = MakeShared<SVerticalBox>();
		leftCol->AddSlot(MakeLabel("SListView", 18.0f), FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		leftCol->AddSlot(listView, FMargin(0.0f), EVerticalBoxSizeRule::Fill, 1.0f);

		auto rightCol = MakeShared<SVerticalBox>();
		rightCol->AddSlot(MakeLabel("STreeView", 18.0f), FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		rightCol->AddSlot(treeView, FMargin(0.0f), EVerticalBoxSizeRule::Fill, 1.0f);

		auto splitter = MakeShared<SSplitter>();
		splitter->ApplyStyle(theme.splitter);
		splitter->SetOrientation(ESplitterOrientation::Horizontal);
		splitter->SetSplitRatio(0.42f);
		splitter->SetMinFirstPaneSize(220.0f);
		splitter->SetMinSecondPaneSize(260.0f);
		splitter->SetFirstChild(MakeCard(leftCol, FMargin(10.0f)));
		splitter->SetSecondChild(MakeCard(rightCol, FMargin(10.0f)));

		auto root = MakeShared<SVerticalBox>();
		root->AddSlot(MakeSectionCard(
			"ListView / TreeView / Splitter",
			"This tab shows structured data browsing widgets and a splitter for resizable pane layouts.",
			splitter), FMargin(0.0f));

		return root;
	}

	TSharedPtr<SWidget> BuildLayoutTab()
	{
		const int whiteTexId = (gEnv && gEnv->pRenderer) ? gEnv->pRenderer->GetWhiteTextureId() : 0;

		auto content = MakeShared<SVerticalBox>();
		for (int i = 0; i < 8; ++i)
		{
			auto icon = MakeShared<SImage>();
			icon->SetTextureId(whiteTexId);
			icon->SetDesiredSize(FVector2f(48.0f, 48.0f));
			icon->SetTintColor(FColor(0.28f + 0.04f * static_cast<float>(i), 0.55f, 1.0f, 1.0f));

			auto title = MakeLabel("Layout Card " + std::to_string(i + 1), 20.0f);
			auto desc = MakeParagraph(
				"Demonstrates Border, HorizontalBox, VerticalBox, Image, and ScrollBox composition in a reusable card pattern.",
				620.0f);

			auto textCol = MakeShared<SVerticalBox>();
			textCol->AddSlot(title, FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			textCol->AddSlot(desc, FMargin(0.0f));

			auto row = MakeShared<SHorizontalBox>();
			row->AddSlot(icon, FMargin(0.0f, 0.0f, 14.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
			row->AddSlot(textCol, FMargin(0.0f), EHorizontalBoxSizeRule::Fill, 1.0f);

			content->AddSlot(MakeCard(row, FMargin(14.0f)), FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		}

		auto root = MakeShared<SVerticalBox>();
		root->AddSlot(MakeSectionCard(
			"Layout Containers",
			"This tab is focused on composition and scrolling rather than interaction-heavy widgets.",
			content), FMargin(0.0f));

		auto scroller = MakeShared<SScrollBox>();
		scroller->ApplyStyle(FUIStyleRegistry::Get().GetTheme().scrollBar);
		scroller->SetChild(root);
		return scroller;
	}

	TSharedPtr<SWidget> BuildPagesTab()
	{
		auto root = MakeShared<SVerticalBox>();

		auto intro = MakeShared<SVerticalBox>();
		intro->AddSlot(MakeParagraph(
			"This tab demonstrates runtime page integration. The QuestPanel below is built through UIPageServices and embedded into the tab content.",
			760.0f), FMargin(0.0f, 0.0f, 0.0f, 10.0f));

		m_pagesPreviewText = MakeLabel(
			m_questTextValue.empty() ? "Reach the old ruins and investigate the entrance." : m_questTextValue,
			17.0f);
		m_pagesPreviewText->SetWrap(true);
		m_pagesPreviewText->SetMaxDesiredWidth(740.0f);
		intro->AddSlot(m_pagesPreviewText, FMargin(0.0f));

		root->AddSlot(MakeSectionCard(
			"External Page Host",
			"Presenter binding and resource-driven page construction are preserved in this demo.",
			intro), FMargin(0.0f, 0.0f, 0.0f, 12.0f));

		auto pageHolder = MakeShared<SVerticalBox>();
		if (m_pageContext.IsValid())
		{
			const bool ok = m_pageContext.services->BuildPageInstance("QuestPanel", m_questPanelPage);
			if (ok && m_questPanelPage.GetRootWidget() && m_pageContext.services->CanEmbedInHud("QuestPanel"))
			{
				UpdateQuestPanelTextBinding();
				pageHolder->AddSlot(m_questPanelPage.GetRootWidget(), FMargin(0.0f));
				m_questPanelPage.OnShown();
			}
			else
			{
				pageHolder->AddSlot(MakeLabel("QuestPanel external page failed to build.", 17.0f), FMargin(0.0f));
			}
		}
		else
		{
			pageHolder->AddSlot(MakeLabel("Page context is not valid.", 17.0f), FMargin(0.0f));
		}

		root->AddSlot(MakeSectionCard(
			"QuestPanel",
			"This is the actual external .uipage-driven runtime page instance, not a fake static mock.",
			pageHolder), FMargin(0.0f));

		return root;
	}

	void BuildUI()
	{
		if (m_questPanelPage.IsValid())
		{
			m_questPanelPage.OnHidden();
			m_questPanelPage.Reset();
		}

		const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

		m_rootCanvas = MakeShared<SCanvas>();
		m_safeCanvas = MakeShared<SCanvas>();

		m_rootCanvas->AddChildAt(
			m_safeCanvas,
			m_screenMetrics.safeRectPosition,
			m_screenMetrics.safeRectSize,
			FVector2f(0.0f, 0.0f),
			FVector2f(0.0f, 0.0f),
			0);

		const int whiteTexId = (gEnv && gEnv->pRenderer) ? gEnv->pRenderer->GetWhiteTextureId() : 0;

		auto topBand = MakeShared<SImage>();
		topBand->SetTextureId(whiteTexId);
		topBand->SetTintColor(FColor(0.11f, 0.20f, 0.34f, 0.92f));
		topBand->SetDesiredSize(FVector2f(std::max(100.0f, m_screenMetrics.safeRectSize.x), 88.0f));

		m_safeCanvas->AddChildAt(
			topBand,
			FVector2f(0.0f, 0.0f),
			FVector2f(std::max(100.0f, m_screenMetrics.safeRectSize.x), 88.0f),
			FVector2f(0.0f, 0.0f),
			FVector2f(0.0f, 0.0f),
			0);

		auto headerCol = MakeShared<SVerticalBox>();
		headerCol->AddSlot(MakeLabel("CryUI Control Reference", 26.0f), FMargin(0.0f, 0.0f, 0.0f, 4.0f));
		headerCol->AddSlot(MakeParagraph("A tabbed runtime UI reference page that shows each core widget category in detail.", 780.0f), FMargin(0.0f));

		auto header = MakeCard(headerCol, FMargin(16.0f, 10.0f, 16.0f, 10.0f));

		m_safeCanvas->AddChildAt(
			header,
			FVector2f(0.0f, 0.0f),
			FVector2f(760.0f, 58.0f),
			FVector2f(0.5f, 0.0f),
			FVector2f(0.5f, 0.0f),
			2);

		// Tab styles: use short tab labels + larger padding to avoid clipped text.
		FTabBarStyle tabBarStyle = theme.tabBar;
		tabBarStyle.headerHeight = 42.0f;
		tabBarStyle.tabSpacing = 6.0f;
		tabBarStyle.contentPadding = FMargin(12.0f);

		FTabButtonStyle tabButtonStyle = theme.tabButton;
		tabButtonStyle.padding = FMargin(16.0f, 10.0f, 16.0f, 10.0f);
		tabButtonStyle.textStyle = theme.text;
		tabButtonStyle.textStyle.fontSize = 18.0f;
		tabButtonStyle.textStyle.color = FColor(1.0f, 1.0f, 1.0f, 1.0f);

		auto tabBar = MakeShared<STabBar>();
		tabBar->ApplyStyle(tabBarStyle, tabButtonStyle);
		tabBar->AddTab("hud", "HUD", BuildHudTab());
		tabBar->AddTab("buttons", "Buttons", BuildButtonsTab());
		tabBar->AddTab("forms", "Forms", BuildFormsTab());
		tabBar->AddTab("data", "Data", BuildDataTab());
		tabBar->AddTab("layout", "Layout", BuildLayoutTab());
		tabBar->AddTab("pages", "Pages", BuildPagesTab());

		auto tabShell = MakeCard(tabBar, FMargin(14.0f));

		m_safeCanvas->AddChildAt(
			tabShell,
			FVector2f(0.0f, 108.0f),
			FVector2f(
				std::max(840.0f, m_screenMetrics.safeRectSize.x),
				std::max(520.0f, m_screenMetrics.safeRectSize.y - 170.0f)),
			FVector2f(0.0f, 0.0f),
			FVector2f(0.0f, 0.0f),
			3);

		m_feedbackText = MakeLabel(
			"Interact with widgets in the current tab to see feedback here.",
			17.0f);
		m_feedbackText->SetWrap(true);
		m_feedbackText->SetMaxDesiredWidth(900.0f);

		m_hintText = m_feedbackText;

		auto footer = MakeCard(m_feedbackText, FMargin(12.0f, 8.0f, 12.0f, 8.0f));

		m_safeCanvas->AddChildAt(
			footer,
			FVector2f(0.0f, -52.0f),
			FVector2f(900.0f, 42.0f),
			FVector2f(0.5f, 1.0f),
			FVector2f(0.5f, 1.0f),
			4);

		SetChild(m_rootCanvas);

		SetHealth(m_healthCurrent, m_healthMax);
		SetMana(m_manaCurrent, m_manaMax);

		if (!m_questTextValue.empty())
		{
			UpdateQuestPanelTextBinding();
		}
		else
		{
			SetQuestText("Reach the old ruins and investigate the entrance.");
		}

		if (!m_hintTextValue.empty())
		{
			SetHintText(m_hintTextValue);
		}
	}

private:
	FUIPageContext m_pageContext;
	FCryUIScreenMetrics m_screenMetrics;

	CUIPageInstance m_questPanelPage;

	TSharedPtr<SCanvas> m_rootCanvas;
	TSharedPtr<SCanvas> m_safeCanvas;

	TSharedPtr<SProgressBar> m_hpBar;
	TSharedPtr<SProgressBar> m_mpBar;

	TSharedPtr<STextBlock> m_hpValueText;
	TSharedPtr<STextBlock> m_mpValueText;
	TSharedPtr<STextBlock> m_feedbackText;
	TSharedPtr<STextBlock> m_hintText;
	TSharedPtr<STextBlock> m_pagesPreviewText;
	TSharedPtr<STextBlock> m_hudSummaryText;

	float m_healthCurrent = 72.0f;
	float m_healthMax = 100.0f;
	float m_manaCurrent = 40.0f;
	float m_manaMax = 70.0f;

	std::string m_questTextValue;
	std::string m_hintTextValue;
};

}