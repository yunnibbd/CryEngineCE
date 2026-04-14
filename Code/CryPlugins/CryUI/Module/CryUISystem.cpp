#include "StdAfx.h"
#include "CryUISystem.h"
#include "Core/UIStyle.h"
#include "Core/UITypes.h"
#include "Widgets/SBorder.h"
#include "Widgets/SSplitter.h"
#include "Widgets/SPopupLayer.h"
#include "Widgets/SDialog.h"
#include "Widgets/SProgressBar.h"
#include "Widgets/SListView.h"
#include "Widgets/SScrollBox.h"
#include "Widgets/STreeView.h"
#include "Widgets/SVerticalBox.h"
#include "Widgets/SEditableText.h"
#include "Widgets/SPropertyInspector.h"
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
	BuildRuntimeTestUI();
}

void CCryUISystem::BuildRuntimeTestUI()
{
	m_runtime.Initialize(m_window.get(), m_viewSize);

	// 可选：初始化一些测试数据
	m_runtime.SetHealth(72.0f, 100.0f);
	m_runtime.SetMana(40.0f, 70.0f);
	m_runtime.SetQuestText("Reach the old ruins\nand investigate the entrance.");
	m_runtime.SetHintText("Press ESC to toggle pause menu");
}

void CCryUISystem::BuildDevToolsTestUI()
{
	const FUITheme& theme = FUIStyleRegistry::Get().GetTheme();

	auto root = MakeShared<SCanvas>();

	// =========================================================
	// 左侧：资源树
	// =========================================================
	auto leftPanel = MakeShared<SVerticalBox>();

	auto treeView = MakeShared<STreeView>();
	treeView->ApplyStyle(theme.treeView);

	using TTreeNode = STreeView::STreeNode;

	std::vector<std::shared_ptr<TTreeNode>> roots;
	std::unordered_map<STreeView::STreeNode*, std::shared_ptr<SInspectableObject>> nodeToInspectable;

	auto makeInspectable = [](const char* displayName)
		{
			auto obj = std::make_shared<SInspectableObject>();
			obj->displayName = displayName;
			return obj;
		};

	auto addBoolProp = [](std::shared_ptr<SInspectableObject>& obj, const char* category, const char* name, bool value)
		{
			SPropertyItem p;
			p.category = category;
			p.name = name;
			p.type = EPropertyType::Bool;
			p.boolValue = value;
			obj->properties.push_back(p);
		};

	auto addFloatProp = [](std::shared_ptr<SInspectableObject>& obj, const char* category, const char* name, float value, float minV, float maxV, float step)
		{
			SPropertyItem p;
			p.category = category;
			p.name = name;
			p.type = EPropertyType::Float;
			p.floatValue = value;
			p.minValue = minV;
			p.maxValue = maxV;
			p.stepValue = step;
			obj->properties.push_back(p);
		};

	auto addStringProp = [](std::shared_ptr<SInspectableObject>& obj, const char* category, const char* name, const char* value)
		{
			SPropertyItem p;
			p.category = category;
			p.name = name;
			p.type = EPropertyType::String;
			p.stringValue = value;
			obj->properties.push_back(p);
		};

	// Characters
	{
		auto characters = STreeView::MakeNode("Characters");
		characters->isFolder = true;
		characters->iconTextureId = m_treeIcons.folder;

		auto charactersObj = makeInspectable("Characters");
		addBoolProp(charactersObj, "Render", "Visible", true);
		addBoolProp(charactersObj, "Render", "Locked", false);
		addStringProp(charactersObj, "", "Category", "Characters");
		nodeToInspectable[characters.get()] = charactersObj;

		auto hero = STreeView::MakeNode("Hero");
		hero->isFolder = true;
		hero->iconTextureId = m_treeIcons.folder;

		auto heroObj = makeInspectable("Hero");
		addBoolProp(heroObj, "Render", "Visible", true);
		addBoolProp(heroObj, "Render", "Locked", false);
		addFloatProp(heroObj, "Transform", "LOD Distance", 40.0f, 0.0f, 200.0f, 1.0f);
		addStringProp(heroObj, "", "Asset Path", "Objects/Characters/Hero");
		nodeToInspectable[hero.get()] = heroObj;

		auto heroBody = STreeView::MakeNode("hero_body.cgf");
		heroBody->iconTextureId = m_treeIcons.model;

		auto heroBodyObj = makeInspectable("hero_body.cgf");
		addBoolProp(heroBodyObj, "Render", "Visible", true);
		addBoolProp(heroBodyObj, "Render", "Cast Shadow", true);
		addFloatProp(heroBodyObj, "Transform", "Scale", 1.0f, 0.1f, 5.0f, 0.1f);
		addFloatProp(heroBodyObj, "Physics", "Mass", 75.0f, 0.0f, 200.0f, 1.0f);
		addStringProp(heroBodyObj, "Material", "Material", "metal.mtl");
		nodeToInspectable[heroBody.get()] = heroBodyObj;

		auto heroAnim = STreeView::MakeNode("hero_anim.caf");
		heroAnim->iconTextureId = m_treeIcons.animation;

		auto heroAnimObj = makeInspectable("hero_anim.caf");
		addBoolProp(heroAnimObj, "Animation", "Loop", true);
		addFloatProp(heroAnimObj, "Animation", "Playback Speed", 1.0f, 0.1f, 3.0f, 0.1f);
		addStringProp(heroAnimObj, "Animation", "Animation Tag", "locomotion");
		nodeToInspectable[heroAnim.get()] = heroAnimObj;

		hero->children.push_back(heroBody);
		hero->children.push_back(heroAnim);

		auto enemy = STreeView::MakeNode("Enemy");
		enemy->isFolder = true;
		enemy->iconTextureId = m_treeIcons.folder;

		auto enemyObj = makeInspectable("Enemy");
		addBoolProp(enemyObj, "Render", "Visible", true);
		addBoolProp(enemyObj, "Render", "Locked", false);
		addFloatProp(enemyObj, "", "Aggro Range", 15.0f, 0.0f, 100.0f, 1.0f);
		addStringProp(enemyObj, "", "Faction", "Hostile");
		nodeToInspectable[enemy.get()] = enemyObj;

		characters->children.push_back(hero);
		characters->children.push_back(enemy);

		roots.push_back(characters);
	}

	// Environment
	{
		auto environment = STreeView::MakeNode("Environment");
		environment->isFolder = true;
		environment->iconTextureId = m_treeIcons.folder;

		auto envObj = makeInspectable("Environment");
		addBoolProp(envObj, "Render", "Visible", true);
		addBoolProp(envObj, "Render", "Streaming", true);
		addStringProp(envObj, "", "Folder", "Objects/Environment");
		nodeToInspectable[environment.get()] = envObj;

		auto rocks = STreeView::MakeNode("Rocks");
		rocks->isFolder = true;
		rocks->iconTextureId = m_treeIcons.folder;

		auto rocksObj = makeInspectable("Rocks");
		addBoolProp(rocksObj, "", "Visible", true);
		addFloatProp(rocksObj, "", "Density", 0.8f, 0.0f, 1.0f, 0.05f);
		addStringProp(rocksObj, "", "Layer", "World");
		nodeToInspectable[rocks.get()] = rocksObj;

		auto rockA = STreeView::MakeNode("rock_a.cgf");
		rockA->iconTextureId = m_treeIcons.model;

		auto rockAObj = makeInspectable("rock_a.cgf");
		addBoolProp(rockAObj, "Render", "Visible", true);
		addBoolProp(rockAObj, "Render", "Collision", true);
		addFloatProp(rockAObj, "Transform", "Scale", 1.0f, 0.1f, 5.0f, 0.1f);
		addStringProp(rockAObj, "", "Material", "stone.mtl");
		nodeToInspectable[rockA.get()] = rockAObj;

		rocks->children.push_back(rockA);
		environment->children.push_back(rocks);
		roots.push_back(environment);
	}

	// Materials
	{
		auto materials = STreeView::MakeNode("Materials");
		materials->isFolder = true;
		materials->iconTextureId = m_treeIcons.folder;

		auto matFolderObj = makeInspectable("Materials");
		addBoolProp(matFolderObj, "Render", "Visible", true);
		addStringProp(matFolderObj, "", "Folder", "Materials");
		nodeToInspectable[materials.get()] = matFolderObj;

		auto metal = STreeView::MakeNode("metal.mtl");
		metal->iconTextureId = m_treeIcons.material;

		auto metalObj = makeInspectable("metal.mtl");
		addBoolProp(metalObj, "Surface", "Two Sided", false);
		addFloatProp(metalObj, "Surface", "Roughness", 0.35f, 0.0f, 1.0f, 0.01f);
		addFloatProp(metalObj, "Surface", "Metalness", 1.0f, 0.0f, 1.0f, 0.01f);
		addStringProp(metalObj, "", "Shader", "Illum");
		nodeToInspectable[metal.get()] = metalObj;

		materials->children.push_back(metal);
		roots.push_back(materials);
	}

	treeView->SetRoots(roots);

	leftPanel->AddSlot(
		treeView,
		FMargin(0.0f),
		EVerticalBoxSizeRule::Fill,
		1.0f);

	auto leftBorder = MakeShared<SBorder>();
	leftBorder->ApplyStyle(theme.panelBorder);
	leftBorder->SetChild(leftPanel);

	// =========================================================
	// 右侧：属性面板
	// =========================================================
	auto propertyInspector = MakeShared<SPropertyInspector>();
	propertyInspector->ApplyTheme(theme);

	treeView->SetOnSelectionChanged([propertyInspector, nodeToInspectable](const std::shared_ptr<STreeView::STreeNode>& node) mutable
		{
			if (!node)
			{
				propertyInspector->SetObject(nullptr);
				return;
			}

			auto it = nodeToInspectable.find(node.get());
			if (it != nodeToInspectable.end())
			{
				propertyInspector->SetObject(it->second);
				CryLogAlways("[CryUI] Inspector Set Object: %s", it->second->displayName.c_str());
			}
			else
			{
				propertyInspector->SetObject(nullptr);
			}
		});

	auto rightBorder = MakeShared<SBorder>();
	rightBorder->ApplyStyle(theme.panelBorder);
	rightBorder->SetChild(propertyInspector);

	// =========================================================
	// Splitter
	// =========================================================
	auto splitter = MakeShared<SSplitter>();
	splitter->ApplyStyle(theme.splitter);
	splitter->SetOrientation(ESplitterOrientation::Horizontal);
	splitter->SetSplitRatio(0.30f);
	splitter->SetMinFirstPaneSize(220.0f);
	splitter->SetMinSecondPaneSize(340.0f);
	splitter->SetFirstChild(leftBorder);
	splitter->SetSecondChild(rightBorder);

	root->AddChildAt(
		splitter,
		FVector2f(60.0f, 60.0f),
		FVector2f(1100.0f, 680.0f));

	m_window->SetRoot(root);
	m_window->Resize(m_viewSize);

	CryLogAlways("[CryUI] Property Inspector Test UI Built");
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

	// =========================================================
	// Mouse
	// =========================================================
	if (event.deviceType == eIDT_Mouse)
	{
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

		return false;
	}

	// =========================================================
	// Keyboard
	// =========================================================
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

		// 最小 ASCII 字符输入兜底
		if (IsSingleAsciiKeyName(event.keyName.key))
		{
			FCharacterEvent charEvent;
			charEvent.codepoint = static_cast<uint32_t>(event.keyName[0]);
			m_app.OnChar(charEvent);
			return false;
		}

		return false;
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