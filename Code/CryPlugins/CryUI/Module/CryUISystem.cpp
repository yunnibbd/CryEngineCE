#include "StdAfx.h"
#include "CryUISystem.h"
#include "Core/UIStyle.h"
#include "Core/UITypes.h"
#include "Widgets/SBorder.h"
#include "Widgets/SSplitter.h"
#include "Widgets/SListView.h"
#include "Widgets/SScrollBox.h"
#include "Widgets/STreeView.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SEditableText.h"
#include "Widgets/SCheckBox.h"
#include "Widgets/SSlider.h"
#include "Widgets/STabBar.h"
#include "Widgets/STabButton.h"
#include "Rendering/IUIRenderer.h"
#include "Widgets/SHorizontalBox.h"
#include "Rendering/CrySimpleUIRenderer.h"
#include "Widgets/SImage.h"
#include <CryRenderer/ITexture.h>
#include <CryRenderer/IRenderer.h>
#include <CryFont/IFont.h>
#include <CryInput/IHardwareMouse.h>

namespace CryUI
{

CryUI::EKeyCode MapInputKey(const EKeyId keyId)
{
	switch (keyId)
	{
	case eKI_Backspace: return CryUI::EKeyCode::Backspace;
	case eKI_Delete:    return CryUI::EKeyCode::DeleteKey;
	case eKI_Left:      return CryUI::EKeyCode::Left;
	case eKI_Right:     return CryUI::EKeyCode::Right;
	case eKI_Home:      return CryUI::EKeyCode::Home;
	case eKI_End:       return CryUI::EKeyCode::End;
	case eKI_Enter:     return CryUI::EKeyCode::Enter;
	case eKI_Escape:    return CryUI::EKeyCode::Escape;
	case eKI_Tab:       return CryUI::EKeyCode::Tab;
	case eKI_Space:     return CryUI::EKeyCode::Space;
	default:            return CryUI::EKeyCode::Unknown;
	}
}

bool IsSingleAsciiKeyName(const string& keyName)
{
	return keyName.length() == 1;
}

CCryUISystem::CCryUISystem() = default;

CCryUISystem::~CCryUISystem()
{
	if (gEnv && gEnv->pInput)
	{
		gEnv->pInput->RemoveEventListener(this);
	}
}

void CCryUISystem::Initialize(int width, int height)
{
	m_viewSize = FVector2f((float)width, (float)height);
	auto pRenderer = std::make_unique<CCrySimpleUIRenderer>();

	if (gEnv && gEnv->pCryFont)
	{
		IFFont* pFont = gEnv->pCryFont->GetFont("default");
		if (!pFont)
		{
			pFont = gEnv->pCryFont->GetFont("default.xml");
		}
		pRenderer->SetDefaultFont(pFont);

		if (pFont)
		{
			CryLogAlways("[CryUI] Default font assigned");
		}
		else
		{
			CryLogAlways("[CryUI] Default font not found");
		}
	}

	if (gEnv && gEnv->pInput)
	{
		gEnv->pInput->AddEventListener(this);
	}

	m_renderer = std::move(pRenderer);

	m_window = MakeShared<UIWindow>();
	m_app.SetMainWindow(m_window);
	m_app.Resize(m_viewSize);

	LoadTreeIcons();

	BuildTestUI();
}

int CCryUISystem::LoadIconTextureId(const char* path)
{
	if (!gEnv || !gEnv->pRenderer || !path || !path[0])
	{
		return 0;
	}

	ITexture* pTexture = gEnv->pRenderer->EF_LoadTexture(
		path,
		FT_DONT_STREAM | FT_DONT_RELEASE);

	if (!pTexture)
	{
		CryLogAlways("[CryUI] Failed to load tree icon: %s", path);
		return 0;
	}

	const int texId = pTexture->GetTextureID();
	CryLogAlways("[CryUI] Loaded tree icon: %s -> %d", path, texId);
	return texId;
}

void CCryUISystem::LoadTreeIcons()
{
	//TODO 稍微替换路径
	m_treeIcons.folder = LoadIconTextureId("Assets/UI/Icons/folder.dds");
	m_treeIcons.model = LoadIconTextureId("Assets/UI/Icons/model.dds");
	m_treeIcons.material = LoadIconTextureId("Assets/UI/Icons/material.dds");
	m_treeIcons.animation = LoadIconTextureId("Assets/UI/Icons/animation.dds");
	m_treeIcons.file = LoadIconTextureId("Assets/UI/Icons/file.dds");

	CryLogAlways(
		"[CryUI] Tree icons loaded: folder=%d model=%d material=%d animation=%d file=%d",
		m_treeIcons.folder,
		m_treeIcons.model,
		m_treeIcons.material,
		m_treeIcons.animation,
		m_treeIcons.file);
}

void CCryUISystem::Update(float deltaTime)
{
	m_app.Tick(deltaTime);

	if (m_renderer)
	{
		m_renderer->Render(m_app.GetDrawList());
	}
}

void CCryUISystem::BuildTestUI()
{
	const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

	auto root = MakeShared<SCanvas>();

	// =========================================================
	// 左侧：资源列表
	// =========================================================
	auto leftPanel = MakeShared<SVerticalBox>();

	{
		auto title = MakeShared<STextBlock>();
		title->SetText("Assets");
		title->ApplyStyle(theme.defaultText);
		title->SetFontSize(22.0f);

		leftPanel->AddSlot(
			title,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto);

		auto treeView = MakeShared<STreeView>();
		treeView->ApplyStyle(theme.treeView);

		using TNode = STreeView::STreeNode;

		std::vector<std::shared_ptr<TNode>> roots;

		// Characters
		{
			auto characters = STreeView::MakeNode("Characters");
			characters->isFolder = true;
			characters->iconTextureId = m_treeIcons.folder;

			auto hero = STreeView::MakeNode("Hero");
			hero->isFolder = true;
			hero->iconTextureId = m_treeIcons.folder;

			auto heroBody = STreeView::MakeNode("hero_body.cgf");
			heroBody->iconTextureId = m_treeIcons.model;

			auto heroHead = STreeView::MakeNode("hero_head.cgf");
			heroHead->iconTextureId = m_treeIcons.model;

			auto heroAnim = STreeView::MakeNode("hero_anim.caf");
			heroAnim->iconTextureId = m_treeIcons.animation;

			hero->children.push_back(heroBody);
			hero->children.push_back(heroHead);
			hero->children.push_back(heroAnim);

			auto enemy = STreeView::MakeNode("Enemy");
			enemy->isFolder = true;
			enemy->iconTextureId = m_treeIcons.folder;

			auto enemyBody = STreeView::MakeNode("enemy_body.cgf");
			enemyBody->iconTextureId = m_treeIcons.model;

			auto enemyWeapon = STreeView::MakeNode("enemy_weapon.cgf");
			enemyWeapon->iconTextureId = m_treeIcons.model;

			enemy->children.push_back(enemyBody);
			enemy->children.push_back(enemyWeapon);

			characters->children.push_back(hero);
			characters->children.push_back(enemy);

			roots.push_back(characters);
		}

		// Environment
		{
			auto environment = STreeView::MakeNode("Environment");
			environment->isFolder = true;
			environment->iconTextureId = m_treeIcons.folder;

			auto rocks = STreeView::MakeNode("Rocks");
			rocks->isFolder = true;
			rocks->iconTextureId = m_treeIcons.folder;

			auto rockA = STreeView::MakeNode("rock_a.cgf");
			rockA->iconTextureId = m_treeIcons.model;

			auto rockB = STreeView::MakeNode("rock_b.cgf");
			rockB->iconTextureId = m_treeIcons.model;

			auto rockC = STreeView::MakeNode("rock_c.cgf");
			rockC->iconTextureId = m_treeIcons.model;

			rocks->children.push_back(rockA);
			rocks->children.push_back(rockB);
			rocks->children.push_back(rockC);

			auto trees = STreeView::MakeNode("Trees");
			trees->isFolder = true;
			trees->iconTextureId = m_treeIcons.folder;

			auto treeOak = STreeView::MakeNode("tree_oak.cgf");
			treeOak->iconTextureId = m_treeIcons.model;

			auto treePine = STreeView::MakeNode("tree_pine.cgf");
			treePine->iconTextureId = m_treeIcons.model;

			trees->children.push_back(treeOak);
			trees->children.push_back(treePine);

			auto buildings = STreeView::MakeNode("Buildings");
			buildings->isFolder = true;
			buildings->iconTextureId = m_treeIcons.folder;

			auto houseSmall = STreeView::MakeNode("house_small.cgf");
			houseSmall->iconTextureId = m_treeIcons.model;

			auto warehouseLarge = STreeView::MakeNode("warehouse_large.cgf");
			warehouseLarge->iconTextureId = m_treeIcons.model;

			buildings->children.push_back(houseSmall);
			buildings->children.push_back(warehouseLarge);

			environment->children.push_back(rocks);
			environment->children.push_back(trees);
			environment->children.push_back(buildings);

			roots.push_back(environment);
		}

		// Materials
		{
			auto materials = STreeView::MakeNode("Materials");
			materials->isFolder = true;
			materials->iconTextureId = m_treeIcons.folder;

			auto metal = STreeView::MakeNode("metal.mtl");
			metal->iconTextureId = m_treeIcons.material;

			auto wood = STreeView::MakeNode("wood.mtl");
			wood->iconTextureId = m_treeIcons.material;

			auto glass = STreeView::MakeNode("glass.mtl");
			glass->iconTextureId = m_treeIcons.material;

			materials->children.push_back(metal);
			materials->children.push_back(wood);
			materials->children.push_back(glass);

			roots.push_back(materials);
		}

		// Misc Files
		{
			auto misc = STreeView::MakeNode("Misc");
			misc->isFolder = true;
			misc->iconTextureId = m_treeIcons.folder;

			auto readme = STreeView::MakeNode("readme.txt");
			readme->iconTextureId = m_treeIcons.file;

			auto notes = STreeView::MakeNode("design_notes.txt");
			notes->iconTextureId = m_treeIcons.file;

			misc->children.push_back(readme);
			misc->children.push_back(notes);

			roots.push_back(misc);
		}

		treeView->SetRoots(roots);

		treeView->SetOnSelectionChanged([](const std::shared_ptr<STreeView::STreeNode>& node)
			{
				if (node)
				{
					CryLogAlways("[CryUI] Tree Selected: %s", node->label.c_str());
				}
			});

		treeView->SetOnItemDoubleClicked([](const std::shared_ptr<STreeView::STreeNode>& node)
			{
				if (node)
				{
					CryLogAlways("[CryUI] Tree DoubleClicked: %s", node->label.c_str());
				}
			});

		treeView->SetOnVisibilityChanged([](const std::shared_ptr<STreeView::STreeNode>& node, bool visible)
			{
				if (node)
				{
					CryLogAlways("[CryUI] Tree Visibility Changed: %s -> %s",
						node->label.c_str(),
						visible ? "Visible" : "Hidden");
				}
			});

		treeView->SetOnLockedChanged([](const std::shared_ptr<STreeView::STreeNode>& node, bool locked)
			{
				if (node)
				{
					CryLogAlways("[CryUI] Tree Locked Changed: %s -> %s",
						node->label.c_str(),
						locked ? "Locked" : "Unlocked");
				}
			});

		leftPanel->AddSlot(
			treeView,
			FMargin(0.0f),
			EVerticalBoxSizeRule::Fill,
			1.0f);
	}

	auto leftBorder = MakeShared<SBorder>();
	leftBorder->ApplyStyle(theme.panelBorder);
	leftBorder->SetChild(leftPanel);

	// =========================================================
	// 右侧 Tab 1: General
	// =========================================================
	auto generalPanel = MakeShared<SVerticalBox>();

	{
		auto title = MakeShared<STextBlock>();
		title->SetText("General Settings");
		title->ApplyStyle(theme.defaultText);
		title->SetFontSize(22.0f);

		generalPanel->AddSlot(
			title,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto);

		auto checkAutoSave = MakeShared<SCheckBox>();
		checkAutoSave->ApplyStyle(theme.checkBox);
		checkAutoSave->SetChecked(true);
		checkAutoSave->SetOnCheckStateChanged([](bool checked)
			{
				CryLogAlways("[CryUI] Auto Save = %s", checked ? "true" : "false");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Enable Auto Save");
			text->ApplyStyle(theme.checkBox.textStyle);
			checkAutoSave->SetChild(text);
		}

		generalPanel->AddSlot(
			checkAutoSave,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			24.0f);

		auto checkStartFullscreen = MakeShared<SCheckBox>();
		checkStartFullscreen->ApplyStyle(theme.checkBox);
		checkStartFullscreen->SetChecked(false);
		checkStartFullscreen->SetOnCheckStateChanged([](bool checked)
			{
				CryLogAlways("[CryUI] Start Fullscreen = %s", checked ? "true" : "false");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Start Fullscreen");
			text->ApplyStyle(theme.checkBox.textStyle);
			checkStartFullscreen->SetChild(text);
		}

		generalPanel->AddSlot(
			checkStartFullscreen,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			24.0f);

		auto buttonRow = MakeShared<SHorizontalBox>();

		auto buttonApply = MakeShared<SButton>();
		buttonApply->ApplyStyle(theme.button);
		buttonApply->SetOnClicked([]()
			{
				CryLogAlways("[CryUI] General Apply Clicked");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Apply");
			text->ApplyStyle(theme.button.textStyle);
			buttonApply->SetChild(text);
		}

		auto buttonReset = MakeShared<SButton>();
		buttonReset->ApplyStyle(theme.button);
		buttonReset->SetOnClicked([]()
			{
				CryLogAlways("[CryUI] General Reset Clicked");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Reset");
			text->ApplyStyle(theme.button.textStyle);
			buttonReset->SetChild(text);
		}

		buttonRow->AddSlot(
			buttonApply,
			FMargin(0.0f, 0.0f, 8.0f, 0.0f),
			EHorizontalBoxSizeRule::Auto,
			1.0f,
			120.0f);

		buttonRow->AddSlot(
			buttonReset,
			FMargin(0.0f),
			EHorizontalBoxSizeRule::Auto,
			1.0f,
			120.0f);

		generalPanel->AddSlot(
			buttonRow,
			FMargin(0.0f, 12.0f, 0.0f, 0.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			40.0f);
	}

	// =========================================================
	// 右侧 Tab 2: Graphics
	// =========================================================
	auto graphicsPanel = MakeShared<SVerticalBox>();

	{
		auto title = MakeShared<STextBlock>();
		title->SetText("Graphics Settings");
		title->ApplyStyle(theme.defaultText);
		title->SetFontSize(22.0f);

		graphicsPanel->AddSlot(
			title,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto);

		auto checkBloom = MakeShared<SCheckBox>();
		checkBloom->ApplyStyle(theme.checkBox);
		checkBloom->SetChecked(true);
		checkBloom->SetOnCheckStateChanged([](bool checked)
			{
				CryLogAlways("[CryUI] Bloom = %s", checked ? "true" : "false");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Enable Bloom");
			text->ApplyStyle(theme.checkBox.textStyle);
			checkBloom->SetChild(text);
		}

		graphicsPanel->AddSlot(
			checkBloom,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			24.0f);

		auto checkVsync = MakeShared<SCheckBox>();
		checkVsync->ApplyStyle(theme.checkBox);
		checkVsync->SetChecked(false);
		checkVsync->SetOnCheckStateChanged([](bool checked)
			{
				CryLogAlways("[CryUI] VSync = %s", checked ? "true" : "false");
			});
		{
			auto text = MakeShared<STextBlock>();
			text->SetText("Enable VSync");
			text->ApplyStyle(theme.checkBox.textStyle);
			checkVsync->SetChild(text);
		}

		graphicsPanel->AddSlot(
			checkVsync,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			24.0f);

		auto sliderLabel = MakeShared<STextBlock>();
		sliderLabel->SetText("Master Volume");
		sliderLabel->ApplyStyle(theme.defaultText);
		sliderLabel->SetFontSize(18.0f);

		graphicsPanel->AddSlot(
			sliderLabel,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto volumeSlider = MakeShared<SSlider>();
		volumeSlider->ApplyStyle(theme.slider);
		volumeSlider->SetRange(0.0f, 100.0f);
		volumeSlider->SetStepSize(1.0f);
		volumeSlider->SetKeyboardStep(5.0f);
		volumeSlider->SetValue(65.0f);
		volumeSlider->SetOnValueChanged([](float value)
			{
				CryLogAlways("[CryUI] Volume = %.0f", value);
			});

		graphicsPanel->AddSlot(
			volumeSlider,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			28.0f);

		auto gammaLabel = MakeShared<STextBlock>();
		gammaLabel->SetText("Gamma");
		gammaLabel->ApplyStyle(theme.defaultText);
		gammaLabel->SetFontSize(18.0f);

		graphicsPanel->AddSlot(
			gammaLabel,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto gammaSlider = MakeShared<SSlider>();
		gammaSlider->ApplyStyle(theme.slider);
		gammaSlider->SetRange(0.5f, 2.5f);
		gammaSlider->SetStepSize(0.1f);
		gammaSlider->SetKeyboardStep(0.1f);
		gammaSlider->SetValue(1.2f);
		gammaSlider->SetOnValueChanged([](float value)
			{
				CryLogAlways("[CryUI] Gamma = %.2f", value);
			});

		graphicsPanel->AddSlot(
			gammaSlider,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto,
			1.0f,
			28.0f);

		auto listTitle = MakeShared<STextBlock>();
		listTitle->SetText("Recent Presets");
		listTitle->ApplyStyle(theme.defaultText);
		listTitle->SetFontSize(18.0f);

		graphicsPanel->AddSlot(
			listTitle,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto presetList = MakeShared<SListView>();
		presetList->ApplyStyle(theme.listView);

		std::vector<std::string> presetItems;
		for (int i = 0; i < 12; ++i)
		{
			char buffer[64];
			cry_sprintf(buffer, "Preset_%02d", i + 1);
			presetItems.push_back(buffer);
		}

		presetList->SetItems(presetItems);

		presetList->SetOnSelectionChanged([](int index, const std::string& item)
			{
				CryLogAlways("[CryUI] Preset Selected: %d %s", index, item.c_str());
			});

		presetList->SetOnItemDoubleClicked([](int index, const std::string& item)
			{
				CryLogAlways("[CryUI] Preset DoubleClicked: %d %s", index, item.c_str());
			});

		graphicsPanel->AddSlot(
			presetList,
			FMargin(0.0f),
			EVerticalBoxSizeRule::Fill,
			1.0f);
	}

	// =========================================================
	// 右侧 Tab 3: About
	// =========================================================
	auto aboutPanel = MakeShared<SVerticalBox>();

	{
		auto title = MakeShared<STextBlock>();
		title->SetText("About CryUI");
		title->ApplyStyle(theme.defaultText);
		title->SetFontSize(22.0f);

		aboutPanel->AddSlot(
			title,
			FMargin(0.0f, 0.0f, 0.0f, 12.0f),
			EVerticalBoxSizeRule::Auto);

		auto desc1 = MakeShared<STextBlock>();
		desc1->SetText("CryUI is a custom runtime UI framework for CryEngine 5.7.1.");
		desc1->ApplyStyle(theme.defaultText);
		desc1->SetFontSize(18.0f);

		aboutPanel->AddSlot(
			desc1,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto desc2 = MakeShared<STextBlock>();
		desc2->SetText("Widgets: Button, CheckBox, Slider, ListView, TabBar, Splitter.");
		desc2->ApplyStyle(theme.defaultText);
		desc2->SetFontSize(18.0f);

		aboutPanel->AddSlot(
			desc2,
			FMargin(0.0f, 0.0f, 0.0f, 8.0f),
			EVerticalBoxSizeRule::Auto);

		auto desc3 = MakeShared<STextBlock>();
		desc3->SetText("This panel is already close to an editor-style runtime UI layout.");
		desc3->ApplyStyle(theme.defaultText);
		desc3->SetFontSize(18.0f);

		aboutPanel->AddSlot(
			desc3,
			FMargin(0.0f),
			EVerticalBoxSizeRule::Auto);
	}

	// =========================================================
	// 右侧：TabBar
	// =========================================================
	auto tabBar = MakeShared<STabBar>();
	tabBar->ApplyStyle(theme.tabBar, theme.tabButton);
	tabBar->AddTab("general", "General", generalPanel);
	tabBar->AddTab("graphics", "Graphics", graphicsPanel);
	tabBar->AddTab("about", "About", aboutPanel);
	tabBar->SetOnTabChanged([](int index)
		{
			CryLogAlways("[CryUI] Active Tab Changed = %d", index);
		});

	auto rightBorder = MakeShared<SBorder>();
	rightBorder->ApplyStyle(theme.panelBorder);
	rightBorder->SetChild(tabBar);

	// =========================================================
	// 中间：Splitter
	// =========================================================
	auto splitter = MakeShared<SSplitter>();
	splitter->ApplyStyle(theme.splitter);
	splitter->SetOrientation(ESplitterOrientation::Horizontal);
	splitter->SetSplitRatio(0.28f);
	splitter->SetMinFirstPaneSize(200.0f);
	splitter->SetMinSecondPaneSize(320.0f);
	splitter->SetFirstChild(leftBorder);
	splitter->SetSecondChild(rightBorder);

	root->AddChildAt(
		splitter,
		FVector2f(60.0f, 60.0f),
		FVector2f(1100.0f, 680.0f));

	m_window->SetRoot(root);
	m_window->Resize(m_viewSize);

	CryLogAlways("[CryUI] BuildTestUI Finished");
}

FPointerEvent CCryUISystem::MakePointerEvent(bool leftDown, bool rightDown) const
{
	FPointerEvent evt;

	float x = 0.0f;
	float y = 0.0f;

	if (gEnv && gEnv->pHardwareMouse)
	{
		gEnv->pHardwareMouse->GetHardwareMouseClientPosition(&x, &y);
	}

	evt.screenPosition = FVector2f(x, y);
	evt.bLeftButtonDown = leftDown;
	evt.bRightButtonDown = rightDown;
	evt.wheelDelta = 0.0f;
	return evt;
}

bool CCryUISystem::OnInputEvent(const SInputEvent& event)
{
	if (!m_window)
		return false;

	if (event.deviceType != eIDT_Mouse)
		return false;

	switch (event.keyId)
	{
	case eKI_MouseX:
	case eKI_MouseY:
	{
		const FPointerEvent evt = MakePointerEvent();
		m_app.OnMouseMove(evt);
		return false;
	}

	case eKI_Mouse1:
	{
		if (event.state & eIS_Pressed)
		{
			const FPointerEvent evt = MakePointerEvent(true, false);
			m_app.OnMouseButtonDown(evt);
			return false;
		}
		else if (event.state & eIS_Released)
		{
			const FPointerEvent evt = MakePointerEvent(false, false);
			m_app.OnMouseButtonUp(evt);
			return false;
		}
		break;
	}

	case eKI_Mouse2:
	{
		if (event.state & eIS_Pressed)
		{
			const FPointerEvent evt = MakePointerEvent(false, true);
			m_app.OnMouseButtonDown(evt);
			return false;
		}
		else if (event.state & eIS_Released)
		{
			const FPointerEvent evt = MakePointerEvent(false, false);
			m_app.OnMouseButtonUp(evt);
			return false;
		}
		break;
	}

	case eKI_MouseWheelUp:
	{
		FPointerEvent evt = MakePointerEvent(false, false);
		evt.wheelDelta = 1.0f;
		m_app.OnMouseWheel(evt);
		return false;
	}

	case eKI_MouseWheelDown:
	{
		FPointerEvent evt = MakePointerEvent(false, false);
		evt.wheelDelta = -1.0f;
		m_app.OnMouseWheel(evt);
		return false;
	}

	default:
		break;
	}

	if (event.deviceType == eIDT_Keyboard && event.state == eIS_Pressed)
	{
		const EKeyCode key = MapInputKey(event.keyId);
		if (key != EKeyCode::Unknown)
		{
			FKeyEvent keyEvent;
			keyEvent.key = key;
			keyEvent.bPressed = true;
			m_app.OnKeyDown(keyEvent);
			return false;
		}

		// 先做最小字符输入：
		// 没有 Unicode 回调时，用 keyName 兜底支持 ASCII 单字符
		if (IsSingleAsciiKeyName(event.keyName.key))
		{
			FCharacterEvent charEvent;
			charEvent.codepoint = static_cast<uint32_t>(event.keyName[0]);
			m_app.OnChar(charEvent);
			return false;
		}
	}

	return false;
}

bool CCryUISystem::OnInputEventUI(const SUnicodeEvent& event)
{
	if (!m_window)
		return false;

	FCharacterEvent charEvent;
	charEvent.codepoint = event.inputChar;
	m_app.OnChar(charEvent);
	return false;
}

}