// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "LensFlareEditor.h"

#include "IEditorImpl.h"
#include "LensFlareView.h"
#include "LensFlareAtomicList.h"
#include "LensFlareElementTree.h"
#include "LensFlareManager.h"
#include "LensFlareItem.h"
#include "LensFlareLibrary.h"
#include "LensFlareUndo.h"
#include "LensFlareLightEntityTree.h"
#include "LogFile.h"
#include "Objects/EntityObject.h"
#include "QT/Widgets/QVarBlockPropertyTree.h"

#include <Controls/QuestionDialog.h>
#include <Dialogs/QGroupDialog.h>
#include <Dialogs/QStringDialog.h>
#include <IObjectManager.h>
#include <Util/Clipboard.h>

#include <CryIcon.h>
#include <QApplication>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QSplitter>
#include <QTimer>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

namespace
{
QWidget* CreateLensFlarePanel(const QString& title, QWidget* pContent)
{
	auto* pPanel = new QFrame;
	pPanel->setFrameShape(QFrame::StyledPanel);
	auto* pPanelLayout = new QVBoxLayout(pPanel);
	pPanelLayout->setContentsMargins(0, 0, 0, 0);
	pPanelLayout->setSpacing(0);

	auto* pTitleBar = new QWidget(pPanel);
	pTitleBar->setFixedHeight(26);
	pTitleBar->setStyleSheet(QStringLiteral("background-color: rgb(51, 51, 51); border-bottom: 1px solid rgb(75, 75, 75);"));
	auto* pTitleLayout = new QHBoxLayout(pTitleBar);
	pTitleLayout->setContentsMargins(4, 0, 5, 0);
	pTitleLayout->setSpacing(4);
	auto* pGrip = new QLabel(QStringLiteral("\u22ee"), pTitleBar);
	pGrip->setFixedWidth(5);
	pGrip->setStyleSheet(QStringLiteral("color: rgb(150, 150, 150); border: none; background: transparent;"));
	pTitleLayout->addWidget(pGrip);
	auto* pTitle = new QLabel(title, pTitleBar);
	pTitle->setStyleSheet(QStringLiteral("color: white; border: none; background: transparent;"));
	pTitleLayout->addWidget(pTitle, 1);
	auto* pPin = new QLabel(pTitleBar);
	pPin->setPixmap(CryIcon("icons:Window/Pin.ico").pixmap(12, 12));
	pPin->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
	pTitleLayout->addWidget(pPin);
	pPanelLayout->addWidget(pTitleBar);

	pContent->setParent(pPanel);
	if (auto* pFrame = qobject_cast<QFrame*>(pContent))
		pFrame->setFrameShape(QFrame::NoFrame);
	pPanelLayout->addWidget(pContent, 1);
	return pPanel;
}
}

CLensFlareEditor* CLensFlareEditor::s_pLensFlareEditor = nullptr;
const char* CLensFlareEditor::s_pLensFlareEditorClassName = "Lens Flare Editor";

static const char* LENS_FLARES_CLASSNAME("LENS_FLARE_EDITOR");

REGISTER_VIEWPANE_FACTORY(CLensFlareEditor, "Lens Flare Editor", "Database", true)

CLensFlareEditor::CLensFlareEditor(QWidget* pParent)
	: CQtLibraryDialog(GetIEditorImpl()->GetLensFlareManager(), pParent, new CLensFlareItemTree)
{
	assert(!s_pLensFlareEditor);
	s_pLensFlareEditor = this;
	SetLayoutSettingsKey(QStringLiteral("LensFlareEditor/QtLayout2"));
	SetInitialTreeWidth(400);
	BuildUi();
	ReloadLibs();
}

CLensFlareEditor::~CLensFlareEditor()
{
	QSettings settings;
	if (m_pWorkspaceSplitter)
		settings.setValue(QStringLiteral("LensFlareEditor/QtLayout2/WorkspaceSplitter"), m_pWorkspaceSplitter->saveState());
	if (m_pCenterSplitter)
		settings.setValue(QStringLiteral("LensFlareEditor/QtLayout2/CenterSplitter"), m_pCenterSplitter->saveState());
	if (m_pCenterBottomSplitter)
		settings.setValue(QStringLiteral("LensFlareEditor/QtLayout2/CenterBottomSplitter"), m_pCenterBottomSplitter->saveState());
	if (m_pRightSplitter)
		settings.setValue(QStringLiteral("LensFlareEditor/QtLayout2/RightSplitter"), m_pRightSplitter->saveState());

	if (m_pLensFlareElementTree)
	{
		m_pLensFlareElementTree->UnregisterListener(this);
		m_pLensFlareElementTree->UnregisterListener(m_pLensFlareView);
	}

	// These widgets unregister themselves from this editor during destruction.
	// Destroy them while the editor's listener containers and singleton are
	// still alive; QWidget would otherwise delete them only after the derived
	// members have already been destroyed.
	delete m_pPropertiesTree;
	m_pPropertiesTree = nullptr;
	delete m_pLensFlareAtomicList;
	m_pLensFlareAtomicList = nullptr;
	delete m_pLensFlareView;
	m_pLensFlareView = nullptr;
	delete m_pLensFlareElementTree;
	m_pLensFlareElementTree = nullptr;
	delete m_pLensFlareLightEntityTree;
	m_pLensFlareLightEntityTree = nullptr;
	s_pLensFlareEditor = nullptr;
}

void CLensFlareEditor::BuildUi()
{
	auto* pLibraryTree = GetTreeWidget();
	pLibraryTree->setParent(nullptr);
	QWidget* pLibraryTreePanel = CreateLensFlarePanel(tr("Lens Flare Tree"), pLibraryTree);
	GetContentSplitter()->addWidget(pLibraryTreePanel);

	m_pWorkspaceSplitter = new QSplitter(Qt::Horizontal);
	m_pCenterSplitter = new QSplitter(Qt::Vertical);
	m_pCenterBottomSplitter = new QSplitter(Qt::Horizontal);
	m_pRightSplitter = new QSplitter(Qt::Vertical);

	m_pLensFlareView = new CLensFlareView;
	m_pLensFlareElementTree = new CLensFlareElementTree;
	m_pLensFlareAtomicList = new CLensFlareAtomicList;
	m_pPropertiesTree = new QVarBlockPropertyTree;
	m_pPropertiesTree->setHeaderHidden(true);
	m_pPropertiesTree->SetUpdateCallback([this](IVariable* pVariable) { OnUpdateProperties(pVariable); });
	m_pLensFlareLightEntityTree = new CLensFlareLightEntityTree;

	m_pCenterSplitter->addWidget(CreateLensFlarePanel(tr("Preview"), m_pLensFlareView));
	m_pCenterBottomSplitter->addWidget(CreateLensFlarePanel(tr("Basic Set"), m_pLensFlareAtomicList));
	m_pCenterBottomSplitter->addWidget(CreateLensFlarePanel(tr("Element Tree"), m_pLensFlareElementTree));
	m_pCenterSplitter->addWidget(m_pCenterBottomSplitter);
	m_pRightSplitter->addWidget(CreateLensFlarePanel(tr("Properties"), m_pPropertiesTree));
	m_pRightSplitter->addWidget(CreateLensFlarePanel(tr("Light Entities"), m_pLensFlareLightEntityTree));
	m_pCenterSplitter->setStretchFactor(0, 1);
	m_pCenterSplitter->setStretchFactor(1, 1);
	m_pCenterBottomSplitter->setStretchFactor(0, 1);
	m_pCenterBottomSplitter->setStretchFactor(1, 1);
	m_pRightSplitter->setStretchFactor(0, 1);
	m_pRightSplitter->setStretchFactor(1, 0);
	m_pWorkspaceSplitter->addWidget(m_pCenterSplitter);
	m_pWorkspaceSplitter->addWidget(m_pRightSplitter);
	m_pWorkspaceSplitter->setStretchFactor(0, 1);
	m_pWorkspaceSplitter->setStretchFactor(1, 0);
	GetContentSplitter()->addWidget(m_pWorkspaceSplitter);
	GetContentSplitter()->setStretchFactor(0, 0);
	GetContentSplitter()->setStretchFactor(1, 1);

	QTimer::singleShot(0, this, [this]()
	{
		auto setFirstPaneSize = [](QSplitter* pSplitter, int firstPaneSize)
		{
			const int extent = (pSplitter->orientation() == Qt::Horizontal ? pSplitter->width() : pSplitter->height()) - pSplitter->handleWidth();
			if (pSplitter->count() < 2 || extent <= 1)
				return;
			const int firstSize = qBound(1, firstPaneSize, extent - 1);
			pSplitter->setSizes({ firstSize, extent - firstSize });
		};

		QSettings settings;
		const auto restoreOrDefault = [&settings, &setFirstPaneSize](QSplitter* pSplitter, const char* key, int defaultSize)
		{
			const QByteArray state = settings.value(QString::fromLatin1(key)).toByteArray();
			if (state.isEmpty() || !pSplitter->restoreState(state))
				setFirstPaneSize(pSplitter, defaultSize);
		};

		restoreOrDefault(m_pWorkspaceSplitter, "LensFlareEditor/QtLayout2/WorkspaceSplitter", m_pWorkspaceSplitter->width() - m_pWorkspaceSplitter->handleWidth() - 400);
		restoreOrDefault(m_pCenterSplitter, "LensFlareEditor/QtLayout2/CenterSplitter", (m_pCenterSplitter->height() - m_pCenterSplitter->handleWidth()) / 2);
		restoreOrDefault(m_pCenterBottomSplitter, "LensFlareEditor/QtLayout2/CenterBottomSplitter", (m_pCenterBottomSplitter->width() - m_pCenterBottomSplitter->handleWidth()) / 2);
		restoreOrDefault(m_pRightSplitter, "LensFlareEditor/QtLayout2/RightSplitter", m_pRightSplitter->height() - m_pRightSplitter->handleWidth() - 200);
	});

	m_pLensFlareElementTree->RegisterListener(this);
	m_pLensFlareElementTree->RegisterListener(m_pLensFlareView);
	m_pLensFlareAtomicList->FillAtomicItems();

	AddPageToolBarAction("icons:General/Assign_To_Selection.ico", tr("Assign to Selection"), [this]() { OnAssignFlareToLightEntities(); });
	AddPageToolBarAction("icons:General/Go_To_Selection.ico", tr("Select Assigned Objects"), [this]() { OnSelectAssignedObjects(); });
	AddPageToolBarAction("icons:General/Get_From_Selection.ico", tr("Get from Selection"), [this]() { OnGetFlareFromSelection(); });
	AddPageToolBarAction("icons:General/Copy.ico", tr("Copy Name"), [this]() { OnCopyNameToClipboard(); });

	GetTreeWidget()->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(GetTreeWidget(), &QTreeWidget::customContextMenuRequested, this, &CLensFlareEditor::ShowItemContextMenu);
	connect(GetTreeWidget(), &QTreeWidget::currentItemChanged, this,
		[this](QTreeWidgetItem* pCurrent, QTreeWidgetItem* pPrevious) { SelectLensFlareItem(pCurrent, pPrevious); });
}

CLensFlareLibrary* CLensFlareEditor::GetCurrentLibrary() const
{
	return static_cast<CLensFlareLibrary*>(CQtLibraryDialog::GetCurrentLibrary());
}

CLensFlareItem * CLensFlareEditor::GetSelectedLensFlareItem() const
{
	return GetLensFlareItem(GetLensFlareItemTree()->GetSelectedItem());
}

bool CLensFlareEditor::GetFullSelectedFlareItemName(string& outFullName) const
{
	return GetFullLensFlareItemName(GetLensFlareItemTree()->GetSelectedItem(), outFullName);
}

CLensFlareItem* CLensFlareEditor::GetLensFlareItem(QTreeWidgetItem* pItem) const
{
	if (!pItem || pItem->childCount())
		return NULL;
	return static_cast<CLensFlareItem*>(ItemFromTree(pItem));
}

void CLensFlareEditor::ResetElementTreeControl()
{
	m_pLensFlareElementTree->InvalidateLensFlareItem();
	m_pLensFlareElementTree->DeleteAllItems();
}

void CLensFlareEditor::OnSelectionChanged()
{
	CQtLibraryDialog::OnSelectionChanged();
	UpdateLensFlareItem(GetSelectedLensFlareItem());
}

void CLensFlareEditor::SelectLensFlareItem(QTreeWidgetItem* pItem, QTreeWidgetItem* pPreviousItem)
{
	if (pPreviousItem && CUndo::IsRecording())
	{
		string fullItemName;
		if (GetFullLensFlareItemName(pPreviousItem, fullItemName))
			CUndo::Record(new CUndoLensFlareItemSelectionChange(fullItemName));
	}
	m_pPropertiesTree->Clear();
	if (!pItem)
		return;
	if (QTreeWidgetItem* pParentItem = pItem->parent())
		pParentItem->setExpanded(true);
	CLensFlareItem* pSelectedLensFlareItem = GetSelectedLensFlareItem();
	SelectItem(pSelectedLensFlareItem);
}

void CLensFlareEditor::SelectLensFlareItem(const string& fullItemName)
{
	QTreeWidgetItem* pNewItem = FindLensFlareItemByFullName(fullItemName);
	if (!pNewItem)
		return;
	SelectLensFlareItem(pNewItem, GetLensFlareItemTree()->GetSelectedItem());
}

QTreeWidgetItem* CLensFlareEditor::FindLensFlareItemByFullName(const string& fullName) const
{
	for (int i = 0, iItemSize(m_AllLensFlareTreeItems.size()); i < iItemSize; ++i)
	{
		string comparedFullName;
		if (!GetFullLensFlareItemName(m_AllLensFlareTreeItems[i], comparedFullName))
			continue;
		if (comparedFullName == fullName)
			return m_AllLensFlareTreeItems[i];
	}
	return NULL;
}

void CLensFlareEditor::RemovePropertyItems()
{
	m_pPropertiesTree->Clear();
}

bool CLensFlareEditor::IsExistTreeItem(const string& name, bool bExclusiveSelectedItem)
{
	for (int i = 0, iSize(m_AllLensFlareTreeItems.size()); i < iSize; ++i)
	{
		QTreeWidgetItem* pItem = m_AllLensFlareTreeItems[i];
		if (!pItem)
			continue;
		if (!bExclusiveSelectedItem || pItem != GetLensFlareItemTree()->GetSelectedItem())
		{
			string itemFullName;
			if (GetNameFromTreeItem(pItem, itemFullName))
			{
				if (itemFullName == name)
					return true;
			}
		}
	}

	return false;
}

void CLensFlareEditor::RenameLensFlareItem(CLensFlareItem* pLensFlareItem, const string& newGroupName, const string& newShortName)
{
	if (pLensFlareItem == NULL || newShortName.IsEmpty() || newGroupName.IsEmpty())
		return;

	string oldFullName = pLensFlareItem->GetFullName();
	SetItemName(pLensFlareItem, newGroupName, newShortName);

	QTreeWidgetItem* pItem = GetTreeLensFlareItem(pLensFlareItem);
	if (pItem)
		pItem->setText(0, QString::fromLocal8Bit(newShortName.c_str()));

	UpdateLensOpticsNames(oldFullName, pLensFlareItem->GetFullName());

	pLensFlareItem->SetModified();
}

IOpticsElementBasePtr CLensFlareEditor::FindOptics(const string& itemPath, const string& opticsPath)
{
	CLensFlareItem* pItem = (CLensFlareItem*)GetIEditorImpl()->GetLensFlareManager()->FindItemByName(itemPath);
	if (pItem == NULL)
		return NULL;

	IOpticsElementBasePtr pOptics = pItem->GetOptics();
	if (pOptics == NULL)
		return NULL;

	return LensFlareUtil::FindOptics(pOptics, opticsPath);
}

void CLensFlareEditor::UpdateLensOpticsNames(const string& oldFullName, const string& newFullName)
{
	std::vector<CBaseObject*> pEntityObjects;
	GetIEditorImpl()->GetObjectManager()->FindObjectsOfType(MakeObjectTypeQuery<CEntityObject>(), pEntityObjects);
	for (int i = 0, iObjectSize(pEntityObjects.size()); i < iObjectSize; ++i)
	{
		CEntityObject* pEntity = (CEntityObject*)pEntityObjects[i];
		if (pEntity == NULL)
			continue;
		if (pEntity->CheckFlags(OBJFLAG_DELETED))
			continue;
		if (!pEntity->IsLight())
			continue;
		if (oldFullName == pEntity->GetEntityPropertyString(CEntityObject::s_LensFlarePropertyName))
			pEntity->SetOpticsName(newFullName);
	}
}

bool CLensFlareEditor::GetNameFromTreeItem(QTreeWidgetItem* pItem, string& outName) const
{
	if (!pItem)
	{
		outName = "";
		return true;
	}

	while (pItem)
	{
		outName.Insert(0, pItem->text(0).toLocal8Bit().constData());
		pItem = pItem->parent();
		if (pItem)
			outName.Insert(0, ".");
	}

	return true;
}

QTreeWidgetItem* CLensFlareEditor::GetTreeLensFlareItem(CLensFlareItem* pItem) const
{
	ItemsToTreeMap::const_iterator iItem = m_itemsToTree.find(pItem);
	if (iItem != m_itemsToTree.end())
		return iItem->second;
	return NULL;
}

void CLensFlareEditor::OnCopy()
{
	UpdateClipboard(FLARECLIPBOARDTYPE_COPY);
}

void CLensFlareEditor::OnPaste()
{
	if (!m_pLibrary)
		return;

	CClipboard clipboard;
	if (clipboard.IsEmpty())
		return;

	XmlNodeRef clipboardXML = clipboard.Get();
	if (clipboardXML == NULL)
		return;

	Paste(clipboardXML);
}

void CLensFlareEditor::Paste(XmlNodeRef node)
{
	if (!m_pLibrary || node == NULL)
		return;

	string type;
	node->getAttr("Type", type);

	string sourceGroupName;
	node->getAttr("GroupName", sourceGroupName);

	if (m_pLibrary == NULL)
		return;

	QTreeWidgetItem* pSelectedTreeItem = GetLensFlareItemTree()->GetSelectedItem();
	if (!pSelectedTreeItem)
		return;

	bool bShouldCreateNewGroup(false);
	if (!sourceGroupName.IsEmpty())
	{
		QDialogButtonBox::StandardButton nAnswer = CQuestionDialog::SQuestion("Question", "Do you want to create a new group(YES) or add to the selected group(NO)?", QDialogButtonBox::Yes | QDialogButtonBox::No | QDialogButtonBox::Cancel);
		if (nAnswer == QDialogButtonBox::Cancel)
			return;
		bShouldCreateNewGroup = nAnswer == QDialogButtonBox::Yes;
	}

	string targetGroupName;

	if (bShouldCreateNewGroup)
	{
		targetGroupName = MakeValidName("NewGroup", [this](const string& name, bool& exists) { DoesGroupExist(name, exists); });
	}
	else
	{
		QTreeWidgetItem* pTargetItem = nullptr;
		if (!pSelectedTreeItem->childCount())
		{
			pTargetItem = pSelectedTreeItem->parent();
		}
		else
		{
			pTargetItem = pSelectedTreeItem;
		}

		if (!GetNameFromTreeItem(pTargetItem, targetGroupName))
			return;
	}

	CUndo undo("Copy/Cut & Paste for Lens Flare");
	CLensFlareItem* pNewItem = NULL;

	for (int i = 0, iChildCount(node->getChildCount()); i < iChildCount; ++i)
	{
		LensFlareUtil::SClipboardData clipboardData;
		clipboardData.FillThisFromXmlNode(node->getChild(i));

		_smart_ptr<CLensFlareItem> pSourceItem = (CLensFlareItem*)GetIEditorImpl()->GetLensFlareManager()->FindItemByName(clipboardData.m_LensFlareFullPath);
		if (pSourceItem == NULL)
			continue;

		IOpticsElementBasePtr pSourceOptics = FindOptics(clipboardData.m_LensFlareFullPath, clipboardData.m_LensOpticsPath);
		if (pSourceOptics == NULL)
			continue;

		if (type == FLARECLIPBOARDTYPE_CUT)
		{
			if (clipboardData.m_From == LENSFLARE_ELEMENT_TREE)
				LensFlareUtil::RemoveOptics(pSourceOptics);
			else
				DeleteItem(pSourceItem);
		}

		string sourceName;
		if (clipboardData.m_From == LENSFLARE_ELEMENT_TREE)
			sourceName = LensFlareUtil::GetShortName(pSourceOptics->GetName());
		else
			sourceName = pSourceItem->GetShortName();

		string candidateName = targetGroupName + string(".") + sourceName;
		string validName = MakeValidName(candidateName, [this](const string& name, bool& exists) { DoesItemExist(name, exists); });
		string validShortName = LensFlareUtil::GetShortName(validName);
		pNewItem = AddNewLensFlareItem(targetGroupName, validShortName);
		assert(pNewItem);
		if (pNewItem == NULL)
			continue;

		if (LensFlareUtil::IsGroup(pSourceOptics->GetType()))
		{
			LensFlareUtil::CopyOptics(pSourceOptics, pNewItem->GetOptics(), true);
		}
		else
		{
			IOpticsElementBasePtr pNewOptics = LensFlareUtil::CreateOptics(pSourceOptics);
			if (pNewOptics)
				pNewItem->GetOptics()->AddElement(pNewOptics);
		}

		if (type == FLARECLIPBOARDTYPE_CUT)
		{
			if (clipboardData.m_From == LENSFLARE_ITEM_TREE)
				UpdateLensOpticsNames(pSourceItem->GetFullName(), pNewItem->GetFullName());
			if (pSourceItem != GetSelectedLensFlareItem())
				pSourceItem->UpdateLights();
		}

		LensFlareUtil::UpdateOpticsName(pNewItem->GetOptics());
		LensFlareUtil::ChangeOpticsRootName(pNewItem->GetOptics(), validShortName);

		ReloadItems();
		SelectLensFlareItem(GetTreeLensFlareItem(pNewItem), nullptr);
	}
}

void CLensFlareEditor::OnCut()
{
	UpdateClipboard(FLARECLIPBOARDTYPE_CUT);
}

XmlNodeRef CLensFlareEditor::CreateXML(const char* type) const
{
	std::vector<LensFlareUtil::SClipboardData> clipboardDataList;
	string groupName;
	if (!GetClipboardDataList(clipboardDataList, groupName))
		return NULL;
	return LensFlareUtil::CreateXMLFromClipboardData(type, groupName, false, clipboardDataList);
}

void CLensFlareEditor::UpdateClipboard(const char* type) const
{
	std::vector<LensFlareUtil::SClipboardData> clipboardDataList;
	string groupName;
	if (!GetClipboardDataList(clipboardDataList, groupName))
		return;
	LensFlareUtil::UpdateClipboard(type, groupName, false, clipboardDataList);
}

bool CLensFlareEditor::GetClipboardDataList(std::vector<LensFlareUtil::SClipboardData>& outList, string& outGroupName) const
{
	CLensFlareLibrary* pLibrary = GetCurrentLibrary();
	if (pLibrary == NULL)
		return false;

	std::vector<LensFlareUtil::SClipboardData> clipboardDataList;

	CLensFlareItem* pLensFlareItem = GetSelectedLensFlareItem();
	if (pLensFlareItem)
	{
		clipboardDataList.push_back(LensFlareUtil::SClipboardData(LENSFLARE_ITEM_TREE, pLensFlareItem->GetFullName(), pLensFlareItem->GetShortName()));
	}
	else if (GetSelectedItemStatus() == eSIS_Group)
	{
		QTreeWidgetItem* pSelectedItem = GetLensFlareItemTree()->GetSelectedItem();
		if (!pSelectedItem)
			return false;
		outGroupName = pSelectedItem->text(0).toLocal8Bit().constData();
		for (int index = 0; index < pSelectedItem->childCount(); ++index)
		{
			pLensFlareItem = GetLensFlareItem(pSelectedItem->child(index));
			if (pLensFlareItem)
				clipboardDataList.push_back(LensFlareUtil::SClipboardData(LENSFLARE_ITEM_TREE, pLensFlareItem->GetFullName(), pLensFlareItem->GetShortName()));
		}
	}
	else
	{
		return false;
	}

	outList = clipboardDataList;
	return true;
}

void CLensFlareEditor::OnAddItem()
{
	if (!m_pLibrary)
		return;

	QGroupDialog dlg(QObject::tr("New Flare Name"));
	dlg.SetGroup(m_selectedGroup);

	if (dlg.exec() != QDialog::Accepted || dlg.GetString().IsEmpty())
	{
		return;
	}

	string fullName = m_pItemManager->MakeFullItemName(m_pLibrary, dlg.GetGroup().GetString(), dlg.GetString().GetString());
	if (m_pItemManager->FindItemByName(fullName))
	{
		Warning("Item with name %s already exist", (const char*)fullName);
		return;
	}

	CUndo undo("Add flare library item");

	CLensFlareItem* pNewLensFlare = AddNewLensFlareItem(dlg.GetGroup().GetString(), dlg.GetString().GetString());
	if (pNewLensFlare)
	{
		ReloadItems();
		SelectItem(pNewLensFlare);
	}
}

CLensFlareItem* CLensFlareEditor::AddNewLensFlareItem(const string& groupName, const string& shortName)
{
	CLensFlareItem* pNewFlare = (CLensFlareItem*)m_pItemManager->CreateItem(m_pLibrary);
	if (pNewFlare == NULL)
		return NULL;
	if (!SetItemName(pNewFlare, groupName, shortName))
	{
		m_pItemManager->DeleteItem(pNewFlare);
		return NULL;
	}
	pNewFlare->GetOptics()->SetName(pNewFlare->GetShortName());
	return pNewFlare;
}

void CLensFlareEditor::OnCopyNameToClipboard()
{
	QTreeWidgetItem* pSelectedTreeItem = GetLensFlareItemTree()->GetSelectedItem();
	if (!pSelectedTreeItem)
		return;
	string itemName;
	if (!GetNameFromTreeItem(pSelectedTreeItem, itemName))
		return;
	CClipboard clipboard;
	clipboard.PutString(itemName);
}

void CLensFlareEditor::OnAssignFlareToLightEntities()
{
	CLensFlareItem* pLensFlareItem = GetSelectedLensFlareItem();
	if (pLensFlareItem == NULL)
		return;
	std::vector<CEntityObject*> entityList;
	LensFlareUtil::GetSelectedLightEntities(entityList);

	for (int i = 0, iEntityCount(entityList.size()); i < iEntityCount; ++i)
		entityList[i]->ApplyOptics(pLensFlareItem->GetFullName(), pLensFlareItem->GetOptics());

	LensFlareUtil::ApplyOpticsToSelectedEntityWithComponent(pLensFlareItem->GetFullName(), pLensFlareItem->GetOptics());

	m_pLensFlareLightEntityTree->OnLensFlareChangeItem(pLensFlareItem);
}

void CLensFlareEditor::OnSelectAssignedObjects()
{
	std::vector<CEntityObject*> lightEntities;
	LensFlareUtil::GetLightEntityObjects(lightEntities);

	CLensFlareItem* pLensFlareItem = GetSelectedLensFlareItem();
	if (pLensFlareItem == NULL)
		return;

	int iLightSize(lightEntities.size());
	std::vector<CBaseObject*> assignedObjects;
	assignedObjects.reserve(iLightSize);

	for (int i = 0; i < iLightSize; ++i)
	{
		CEntityObject* pLightEntity = lightEntities[i];
		if (pLightEntity == NULL)
			continue;

		IOpticsElementBasePtr pTargetOptics = pLightEntity->GetOpticsElement();
		if (pTargetOptics == NULL)
			continue;

		if (stricmp(pLensFlareItem->GetFullName(), pTargetOptics->GetName()))
			continue;

		assignedObjects.push_back(pLightEntity);
	}

	if (assignedObjects.empty())
		return;

	GetIEditorImpl()->GetObjectManager()->ClearSelection();
	for (int i = 0, iAssignedObjectsSize(assignedObjects.size()); i < iAssignedObjectsSize; ++i)
		GetIEditorImpl()->GetObjectManager()->AddObjectToSelection(assignedObjects[i]);
}

void CLensFlareEditor::OnGetFlareFromSelection()
{
	CEntityObject* pEntity = LensFlareUtil::GetSelectedLightEntity();
	if (pEntity == NULL)
	{
		CQuestionDialog::SWarning(tr("Warning"), tr("Exactly one light entity must be selected."));
		return;
	}
	if (m_pLibrary == NULL)
		return;

	string fullFlareName = pEntity->GetEntityPropertyString(CEntityObject::s_LensFlarePropertyName);
	int nDotPosition = fullFlareName.Find(".");
	if (nDotPosition == -1)
		return;

	string libraryName = fullFlareName.Left(nDotPosition);
	if (m_pLibrary->GetName() != libraryName)
	{
		GetIEditorImpl()->GetLensFlareManager()->LoadItemByName(fullFlareName);
		SelectLibrary(libraryName);
	}

	ExpandTreeCtrl();
	SelectItemByName(fullFlareName);
}

void CLensFlareEditor::ChangeGroupName(QTreeWidgetItem* pItem, const string& newGroupName)
{
	if (!pItem || newGroupName.IsEmpty())
		return;

	string fullGroupName;
	if (!GetFullLensFlareItemName(pItem, fullGroupName))
		return;

	string fullChangedGroupName(fullGroupName);
	int nPos = fullChangedGroupName.ReverseFind('.');
	if (nPos == -1)
		fullChangedGroupName = newGroupName + ".";
	else
		fullChangedGroupName = fullChangedGroupName.Left(nPos + 1) + newGroupName + ".";

	fullGroupName += ".";

	CLensFlareLibrary* pLensFlareLibrary = GetCurrentLibrary();
	if (!pLensFlareLibrary)
		return;

	std::vector<CLensFlareItem*> ItemsWillBeChanged;
	for (int i = 0, iItemCount(pLensFlareLibrary->GetItemCount()); i < iItemCount; ++i)
	{
		CLensFlareItem* pItem = (CLensFlareItem*)pLensFlareLibrary->GetItem(i);
		if (pItem == NULL)
			continue;
		if (pItem->GetName().Find(fullGroupName) == 0)
			ItemsWillBeChanged.push_back(pItem);
	}

	for (int i = 0, iItemCount(ItemsWillBeChanged.size()); i < iItemCount; ++i)
	{
		CLensFlareItem* pItem = ItemsWillBeChanged[i];

		string oldItemFullName = pItem->GetFullName();
		string newItemName = pItem->GetName();
		newItemName.Replace(fullGroupName, fullChangedGroupName);

		if (i == 0)
			pItem->SetName(newItemName, true, false);
		else if (i == iItemCount - 1)
			pItem->SetName(newItemName, false, true);
		else
			pItem->SetName(newItemName);

		newItemName.Insert(0, ".");
		newItemName.Insert(0, pLensFlareLibrary->GetName());

		UpdateLensOpticsNames(oldItemFullName, newItemName);
	}

	pItem->setText(0, QString::fromLocal8Bit(newGroupName.c_str()));
	GetIEditorImpl()->GetLensFlareManager()->Modified();
}

void CLensFlareEditor::ShowItemContextMenu(const QPoint& position)
{
	QTreeWidgetItem* pItem = GetTreeWidget()->itemAt(position);
	CLensFlareItem* pLensFlareItem = GetLensFlareItem(pItem);
	if (pItem)
		GetTreeWidget()->setCurrentItem(pItem);
	SelectItem(pLensFlareItem);

	QMenu menu(this);
	CClipboard clipboard;
	const bool hasSelection = GetSelectedItemStatus() != eSIS_Unselected;
	QAction* pCut = menu.addAction(tr("Cut"), this, &CLensFlareEditor::OnCut);
	QAction* pCopy = menu.addAction(tr("Copy"), this, &CLensFlareEditor::OnCopy);
	QAction* pPaste = menu.addAction(tr("Paste"), this, &CLensFlareEditor::OnPaste);
	QAction* pClone = menu.addAction(tr("Clone"), this, &CLensFlareEditor::OnClone);
	pCut->setEnabled(hasSelection);
	pCopy->setEnabled(hasSelection);
	pPaste->setEnabled(!clipboard.IsEmpty());
	pClone->setEnabled(hasSelection);
	menu.addSeparator();
	menu.addAction(tr("Rename\tF2"), this, &CLensFlareEditor::OnRenameItem);
	menu.addAction(tr("Delete\tDel"), this, &CLensFlareEditor::OnRemoveItem);
	menu.addSeparator();
	QAction* pAssign = menu.addAction(tr("Assign to Selected Objects"), this, &CLensFlareEditor::OnAssignFlareToLightEntities);
	QAction* pSelectAssigned = menu.addAction(tr("Select Assigned Objects"), this, &CLensFlareEditor::OnSelectAssignedObjects);
	pAssign->setEnabled(pLensFlareItem);
	pSelectAssigned->setEnabled(pLensFlareItem);
	menu.addAction(tr("Copy Name to Clipboard"), this, &CLensFlareEditor::OnCopyNameToClipboard);
	menu.exec(GetTreeWidget()->viewport()->mapToGlobal(position));
}

void CLensFlareEditor::ExpandTreeCtrl()
{
	for (int i = 0, iSize(m_AllLensFlareTreeItems.size()); i < iSize; ++i)
	{
		if (m_AllLensFlareTreeItems[i] == NULL)
			continue;
		m_AllLensFlareTreeItems[i]->setExpanded(true);
	}
}

bool CLensFlareEditor::SelectItemByName(const string& itemName)
{
	CLensFlareItem* pLensFlareItem = (CLensFlareItem*)GetIEditorImpl()->GetLensFlareManager()->FindItemByName(itemName);
	if (pLensFlareItem == NULL)
		return false;
	GetIEditorImpl()->GetLensFlareManager()->SetSelectedItem(pLensFlareItem);

	for (int i = 0, iSize(m_AllLensFlareTreeItems.size()); i < iSize; ++i)
	{
		if (m_AllLensFlareTreeItems[i] == NULL)
			continue;
		if (pLensFlareItem == GetLensFlareItem(m_AllLensFlareTreeItems[i]))
		{
			if (QTreeWidgetItem* pParent = m_AllLensFlareTreeItems[i]->parent())
				pParent->setExpanded(true);
			GetTreeWidget()->setCurrentItem(m_AllLensFlareTreeItems[i]);
			break;
		}
	}

	return true;
}

void CLensFlareEditor::StartEditItem(QTreeWidgetItem* pItem)
{
	if (!pItem)
		return;
	GetTreeWidget()->setFocus();
	GetTreeWidget()->editItem(pItem, 0);
}

bool CLensFlareEditor::GetFullLensFlareItemName(QTreeWidgetItem* pItem, string& outFullName) const
{
	if (!pItem)
		return false;
	do
	{
		outFullName.Insert(0, pItem->text(0).toLocal8Bit().constData());
		pItem = pItem->parent();
		if (pItem)
			outFullName.Insert(0, ".");
	}
	while (pItem);

	return true;
}

CLensFlareEditor::ESelectedItemStatus CLensFlareEditor::GetSelectedItemStatus() const
{
	QTreeWidgetItem* pItem = GetTreeWidget()->currentItem();
	if (!pItem)
		return eSIS_Unselected;
	if (pItem->childCount())
		return eSIS_Group;
	return eSIS_Flare;
}

void CLensFlareEditor::SelectItemInLensFlareElementTreeByName(const string& name)
{
	m_pLensFlareElementTree->SelectTreeItemByName(name);
}

bool CLensFlareEditor::GetSelectedLensFlareName(string& outName) const
{
	string flareItemName;
	const CLensFlareElement::LensFlareElementPtr pElement = m_pLensFlareElementTree->GetCurrentLensFlareElement();
	if (pElement == NULL)
		return false;
	return pElement->GetName(outName);
}

void CLensFlareEditor::ReloadItems()
{
	CQtLibraryDialog::ReloadItems();
	ResetElementTreeControl();
	ResetLensFlareItems();
}

void CLensFlareEditor::ResetLensFlareItems()
{
	m_AllLensFlareTreeItems.clear();
	GetAllLensFlareItems(m_AllLensFlareTreeItems);
}

void CLensFlareEditor::GetAllLensFlareItems(std::vector<QTreeWidgetItem*>& outItemList) const
{
	QTreeWidgetItemIterator iterator(GetTreeWidget());
	while (*iterator)
	{
		outItemList.push_back(*iterator);
		++iterator;
	}
}

void CLensFlareEditor::GetLensFlareItemsUnderSpecificItem(QTreeWidgetItem* pItem, std::vector<QTreeWidgetItem*>& outItemList) const
{
	if (!pItem)
		return;
	outItemList.push_back(pItem);
	for (int index = 0; index < pItem->childCount(); ++index)
		GetLensFlareItemsUnderSpecificItem(pItem->child(index), outItemList);
}

void CLensFlareEditor::OnRemoveItem()
{
	CLensFlareItem* pSelectedLensFlareItem = GetSelectedLensFlareItem();
	CUndo undo("Remove Flare Group Item");

	if (pSelectedLensFlareItem == NULL)
	{
		QTreeWidgetItem* pSelectedGroup = GetTreeWidget()->currentItem();
		if (!pSelectedGroup)
			return;
		string fullLensFlareItemName;
		if (GetFullLensFlareItemName(pSelectedGroup, fullLensFlareItemName))
		{
			const QString question = tr("Delete %1?").arg(QString::fromLocal8Bit(fullLensFlareItemName.c_str()));
			if (CQuestionDialog::SQuestion(tr("Delete Confirmation"), question) == QDialogButtonBox::Yes)
			{
				CLensFlareLibrary* pLensFlareLibrary = GetCurrentLibrary();
				if (pLensFlareLibrary)
				{
					std::vector<_smart_ptr<CLensFlareItem>> deletedItems;
					for (int i = 0, iItemCount(pLensFlareLibrary->GetItemCount()); i < iItemCount; ++i)
					{
						CLensFlareItem* pItem = (CLensFlareItem*)pLensFlareLibrary->GetItem(i);
						if (pItem == NULL)
							continue;
						if (pItem->GetName().Find(fullLensFlareItemName) == -1)
							continue;
						if (m_itemsToTree.find(pItem) != m_itemsToTree.end())
						{
							UpdateLensOpticsNames(pItem->GetFullName(), "");
							m_itemsToTree.erase(pItem);
							deletedItems.push_back(pItem);
						}
					}
					for (int i = 0, iDeleteItemSize(deletedItems.size()); i < iDeleteItemSize; ++i)
					{
						m_pLensFlareLightEntityTree->OnLensFlareDeleteItem(deletedItems[i]);
						DeleteItem(deletedItems[i]);
					}
				}
				GetIEditorImpl()->SetModifiedFlag();
				ReloadItems();
			}
		}
	}
	else
	{
		const QString question = tr("Delete %1?").arg(QString::fromLocal8Bit(pSelectedLensFlareItem->GetName().c_str()));
		// Remove prototype from prototype manager and library.
		if (CQuestionDialog::SQuestion(tr("Delete Confirmation"), question) == QDialogButtonBox::Yes)
		{
			m_pLensFlareLightEntityTree->OnLensFlareDeleteItem(pSelectedLensFlareItem);

			DeleteItem(pSelectedLensFlareItem);
			if (m_itemsToTree.find(pSelectedLensFlareItem) != m_itemsToTree.end())
			{
				UpdateLensOpticsNames(pSelectedLensFlareItem->GetFullName(), "");
				m_itemsToTree.erase(pSelectedLensFlareItem);
				m_pCurrentItem = nullptr;
			}

			GetIEditorImpl()->SetModifiedFlag();
			SelectItem(nullptr);
			ReloadItems();
		}
	}
}

void CLensFlareEditor::OnRenameItem()
{
	QTreeWidgetItem* pSelectedItem = GetTreeWidget()->currentItem();
	if (!pSelectedItem)
		return;

	if (CLensFlareItem* pItem = GetLensFlareItem(pSelectedItem))
	{
		QGroupDialog dialog(tr("Rename Lens Flare"));
		dialog.SetGroup(pItem->GetGroupName());
		dialog.SetString(pItem->GetShortName());
		if (dialog.exec() != QDialog::Accepted || dialog.GetString().IsEmpty())
			return;
		const string newGroup = dialog.GetGroup().GetString();
		const string newName = dialog.GetString().GetString();
		const string fullName = newGroup.empty() ? newName : newGroup + "." + newName;
		if (IsExistTreeItem(fullName, true) || newName.find('.') != string::npos)
		{
			CQuestionDialog::SWarning(tr("Warning"), tr("The name is invalid or already exists."));
			return;
		}
		CUndo undo("Rename Flare Item");
		RenameLensFlareItem(pItem, newGroup, newName);
		LensFlareUtil::ChangeOpticsRootName(pItem->GetOptics(), newName);
		ReloadItems();
		SelectItem(pItem, true);
	}
	else
	{
		QStringDialog dialog(tr("Rename Group"), this, false, true);
		dialog.SetString(pSelectedItem->text(0).toLocal8Bit().constData());
		if (dialog.exec() != QDialog::Accepted || dialog.GetString().IsEmpty())
			return;
		const string newName = dialog.GetString().GetString();
		if (newName.find('.') != string::npos)
			return;
		CUndo undo("Rename Flare Group");
		ChangeGroupName(pSelectedItem, newName);
		ReloadItems();
	}
	GetIEditorImpl()->SetModifiedFlag();
}

void CLensFlareEditor::RegisterLensFlareItemChangeListener(ILensFlareChangeItemListener* pListener)
{
	for (int i = 0, iSize(m_LensFlareChangeItemListenerList.size()); i < iSize; ++i)
	{
		if (m_LensFlareChangeItemListenerList[i] == pListener)
			return;
	}
	m_LensFlareChangeItemListenerList.push_back(pListener);
}

void CLensFlareEditor::UnregisterLensFlareItemChangeListener(ILensFlareChangeItemListener* pListener)
{
	auto iter = m_LensFlareChangeItemListenerList.begin();
	for (; iter != m_LensFlareChangeItemListenerList.end(); ++iter)
	{
		if (*iter == pListener)
		{
			m_LensFlareChangeItemListenerList.erase(iter);
			return;
		}
	}
}

void CLensFlareEditor::UpdateLensFlareItem(CLensFlareItem* pLensFlareItem)
{
	for (int i = 0, iSize(m_LensFlareChangeItemListenerList.size()); i < iSize; ++i)
		m_LensFlareChangeItemListenerList[i]->OnLensFlareChangeItem(pLensFlareItem);
}

void CLensFlareEditor::OnLensFlareChangeElement(CLensFlareElement* pLensFlareElement)
{
	m_pPropertiesTree->Clear();

	if (pLensFlareElement == NULL)
		return;

	// Update properties in a property panel
	if (pLensFlareElement && pLensFlareElement->GetProperties())
	{
		m_pPropertiesTree->SetVarBlock(pLensFlareElement->GetProperties());
		m_pPropertiesTree->setEnabled(true);
	}
}

bool CLensFlareEditor::IsPointInLensFlareElementTree(const QPoint& screenPos) const
{
	return LensFlareUtil::IsPointInWindow(m_pLensFlareElementTree, screenPos);
}

bool CLensFlareEditor::IsPointInLensFlareItemTree(const QPoint& screenPos) const
{
	return LensFlareUtil::IsPointInWindow(GetTreeWidget(), screenPos);
}

void CLensFlareEditor::AddNewItemByAtomicOptics(EFlareType flareType)
{
	if (!LensFlareUtil::IsValidFlare(flareType))
		return;

	QTreeWidgetItem* pSelectedItem = GetTreeWidget()->currentItem();
	if (!pSelectedItem)
		return;

	string groupName;
	QTreeWidgetItem* pParentItem = pSelectedItem->parent();
	if (pParentItem)
		groupName = pParentItem->text(0).toLocal8Bit().constData();
	else
		groupName = pSelectedItem->text(0).toLocal8Bit().constData();

	FlareInfoArray::Props flareProps = FlareInfoArray::Get();
	string itemName = MakeValidName(groupName + string(".") + flareProps.p[flareType].name,
		[this](const string& name, bool& exists) { DoesItemExist(name, exists); });
	CLensFlareItem* pNewItem = AddNewLensFlareItem(groupName, LensFlareUtil::GetShortName(itemName));

	if (pNewItem)
	{
		pNewItem->GetOptics()->AddElement(gEnv->pOpticsManager->Create(flareType));
		ReloadItems();
		SelectLensFlareItem(GetTreeLensFlareItem(pNewItem), nullptr);
	}
}

void CLensFlareEditor::OnUpdateProperties(IVariable* var)
{
	GetIEditorImpl()->GetLensFlareManager()->Modified();
}
