#pragma once

#include "Framework/SCompoundWidget.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBorder.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SHorizontalBox.h"
#include "Widgets/SButton.h"
#include "Widgets/STextBlock.h"
#include "Widgets/SProgressBar.h"
#include "Core/UIStyle.h"
#include "Runtime/ScreenLayoutManager.h"

#include "Runtime/Assets/UIPageContext.h"
#include "Runtime/Assets/UIPageInstance.h"
#include "Runtime/Assets/UIPageServices.h"
#include "Runtime/Assets/QuestPanelContract.h"

#include <algorithm>
#include <cstdio>
#include <string>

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
	}

	void SetQuestText(const std::string& text)
	{
		m_questTextValue = text;
		UpdateQuestPanelTextBinding();
	}

	void SetHintText(const std::string& text)
	{
		m_hintTextValue = text;
		if (m_hintText)
		{
			m_hintText->SetText(m_hintTextValue);
		}
	}

	TSharedPtr<SCanvas> GetRootCanvas() const
	{
		return m_rootCanvas;
	}

private:
	void UpdateQuestPanelTextBinding()
	{
		if (!m_questPanelPage.IsValid())
			return;

		m_questPanelPage.SetPresenterString(kQuestPanelField_QuestText, m_questTextValue);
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

		// =========================================================
		// 顶部标题
		// =========================================================
		auto titleText = MakeShared<STextBlock>();
		titleText->SetText("CryUI Runtime Demo");
		titleText->ApplyStyle(theme.text);

		auto titleBorder = MakeShared<SBorder>();
		titleBorder->ApplyStyle(theme.panelBorder);
		titleBorder->SetPadding(FMargin(14.0f, 10.0f, 14.0f, 10.0f));
		titleBorder->SetChild(titleText);

		m_safeCanvas->AddChildAt(
			titleBorder,
			FVector2f(0.0f, 0.0f),
			FVector2f(280.0f, 48.0f),
			FVector2f(0.5f, 0.0f),
			FVector2f(0.5f, 0.0f),
			1);

		// =========================================================
		// 左上 HUD
		// =========================================================
		auto hpLabel = MakeShared<STextBlock>();
		hpLabel->SetText("HP");
		hpLabel->ApplyStyle(theme.text);

		m_hpBar = MakeShared<SProgressBar>();
		m_hpBar->SetPercent(0.72f);
		m_hpBar->SetDesiredSize(FVector2f(220.0f, 20.0f));
		m_hpBar->SetFillColor(FColor(0.86f, 0.28f, 0.28f, 1.0f));
		m_hpBar->SetBackgroundColor(FColor(0.18f, 0.10f, 0.12f, 0.95f));
		m_hpBar->SetBorderColor(FColor(0.42f, 0.22f, 0.24f, 1.0f));

		m_hpValueText = MakeShared<STextBlock>();
		m_hpValueText->SetText("72 / 100");
		m_hpValueText->ApplyStyle(theme.text);

		auto hpRow = MakeShared<SHorizontalBox>();
		hpRow->AddSlot(hpLabel, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		hpRow->AddSlot(m_hpBar, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		hpRow->AddSlot(m_hpValueText, FMargin(0.0f), EHorizontalBoxSizeRule::Auto);

		auto mpLabel = MakeShared<STextBlock>();
		mpLabel->SetText("MP");
		mpLabel->ApplyStyle(theme.text);

		m_mpBar = MakeShared<SProgressBar>();
		m_mpBar->SetPercent(0.58f);
		m_mpBar->SetDesiredSize(FVector2f(220.0f, 20.0f));
		m_mpBar->SetFillColor(FColor(0.26f, 0.58f, 1.0f, 1.0f));
		m_mpBar->SetBackgroundColor(FColor(0.10f, 0.14f, 0.20f, 0.95f));
		m_mpBar->SetBorderColor(FColor(0.24f, 0.40f, 0.62f, 1.0f));

		m_mpValueText = MakeShared<STextBlock>();
		m_mpValueText->SetText("40 / 70");
		m_mpValueText->ApplyStyle(theme.text);

		auto mpRow = MakeShared<SHorizontalBox>();
		mpRow->AddSlot(mpLabel, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		mpRow->AddSlot(m_mpBar, FMargin(0.0f, 0.0f, 10.0f, 0.0f), EHorizontalBoxSizeRule::Auto);
		mpRow->AddSlot(m_mpValueText, FMargin(0.0f), EHorizontalBoxSizeRule::Auto);

		auto hudTitle = MakeShared<STextBlock>();
		hudTitle->SetText("Player HUD");
		hudTitle->ApplyStyle(theme.text);

		auto hudBox = MakeShared<SVerticalBox>();
		hudBox->AddSlot(hudTitle, FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		hudBox->AddSlot(hpRow, FMargin(0.0f, 0.0f, 0.0f, 10.0f));
		hudBox->AddSlot(mpRow, FMargin(0.0f));

		auto hudBorder = MakeShared<SBorder>();
		hudBorder->ApplyStyle(theme.panelBorder);
		hudBorder->SetPadding(FMargin(14.0f));
		hudBorder->SetChild(hudBox);

		m_safeCanvas->AddChildAt(
			hudBorder,
			FVector2f(0.0f, 0.0f),
			FVector2f(420.0f, 120.0f),
			FVector2f(0.0f, 0.0f),
			FVector2f(0.0f, 0.0f),
			2);

		// =========================================================
		// 右上 Quest（正式机制：共享 UIPageServices）
		// =========================================================
		if (m_pageContext.IsValid())
		{
			const bool ok = m_pageContext.services->BuildPageInstance("QuestPanel", m_questPanelPage);
			const EUIPageHostType hostType = m_pageContext.services->GetPageHostType("QuestPanel");

			if (ok && m_questPanelPage.GetRootWidget())
			{
				if (!m_pageContext.services->CanEmbedInHud("QuestPanel"))
				{
					CryLogAlways("[CryUI] QuestPanel page type is not HudPanel, cannot embed into HUD");
				}
				else
				{
					UpdateQuestPanelTextBinding();

					m_safeCanvas->AddChildAt(
						m_questPanelPage.GetRootWidget(),
						FVector2f(0.0f, 0.0f),
						FVector2f(280.0f, 110.0f),
						FVector2f(1.0f, 0.0f),
						FVector2f(1.0f, 0.0f),
						2);

					m_questPanelPage.OnShown();
				}
			}
			else
			{
				CryLogAlways("[CryUI] Failed to build QuestPanel page instance");
			}
		}

		// =========================================================
		// 中间提示
		// =========================================================
		m_hintText = MakeShared<STextBlock>();
		m_hintText->SetText("Press ESC to toggle pause menu");
		m_hintText->ApplyStyle(theme.text);

		auto tipBorder = MakeShared<SBorder>();
		tipBorder->ApplyStyle(theme.panelBorder);
		tipBorder->SetPadding(FMargin(12.0f, 8.0f, 12.0f, 8.0f));
		tipBorder->SetChild(m_hintText);

		m_safeCanvas->AddChildAt(
			tipBorder,
			FVector2f(0.0f, -180.0f),
			FVector2f(340.0f, 40.0f),
			FVector2f(0.5f, 0.5f),
			FVector2f(0.5f, 0.5f),
			4);

		// =========================================================
		// 底部技能栏
		// =========================================================
		auto skillBar = MakeShared<SHorizontalBox>();

		for (int i = 0; i < 5; ++i)
		{
			auto skillText = MakeShared<STextBlock>();

			char label[16];
			std::snprintf(label, sizeof(label), "Skill %d", i + 1);
			skillText->SetText(label);
			skillText->ApplyStyle(theme.text);

			auto skillButton = MakeShared<SButton>();
			skillButton->ApplyStyle(theme.button);
			skillButton->SetChild(skillText);
			skillButton->SetOnClicked([i]()
				{
					CryLogAlways("[CryUI] Clicked skill slot: %d", i + 1);
				});

			skillBar->AddSlot(skillButton, FMargin(6.0f), EHorizontalBoxSizeRule::Auto);
		}

		auto skillBorder = MakeShared<SBorder>();
		skillBorder->ApplyStyle(theme.panelBorder);
		skillBorder->SetPadding(FMargin(10.0f));
		skillBorder->SetChild(skillBar);

		m_safeCanvas->AddChildAt(
			skillBorder,
			FVector2f(0.0f, 0.0f),
			FVector2f(520.0f, 84.0f),
			FVector2f(0.5f, 1.0f),
			FVector2f(0.5f, 1.0f),
			3);

		SetChild(m_rootCanvas);

		SetHealth(m_healthCurrent, m_healthMax);
		SetMana(m_manaCurrent, m_manaMax);

		if (!m_hintTextValue.empty())
		{
			m_hintText->SetText(m_hintTextValue);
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
	TSharedPtr<STextBlock> m_hintText;

	float m_healthCurrent = 72.0f;
	float m_healthMax = 100.0f;
	float m_manaCurrent = 40.0f;
	float m_manaMax = 70.0f;

	std::string m_questTextValue;
	std::string m_hintTextValue;
};

}