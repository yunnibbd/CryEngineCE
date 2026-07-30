// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "IEditorImpl.h"
#include "LensFlareElementTree.h"
#include "LensFlareItem.h"
#include "LensFlareManager.h"
#include "LensFlareUndo.h"
#include "LensFlareEditor.h"
#include "LensFlareLibrary.h"
#include "Util/Clipboard.h"

#include <Controls/QuestionDialog.h>

#include <QContextMenuEvent>
#include <QCursor>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QTreeWidgetItemIterator>

CLensFlareElementTree::CLensFlareElementTree(QWidget* pParent)
	: CLensFlareTreeWidget(pParent)
{
	CLensFlareEditor::GetLensFlareEditor()->RegisterLensFlareItemChangeListener(this);
	setDragEnabled(true);
	setMouseTracking(true);
	connect(this, &QTreeWidget::currentItemChanged, this, &CLensFlareElementTree::OnCurrentItemChanged);
	connect(this, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* pItem, int) { OnItemChanged(pItem); });
}

CLensFlareElementTree::~CLensFlareElementTree()
{
	if (CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor())
		pEditor->UnregisterLensFlareItemChangeListener(this);
}

void CLensFlareElementTree::RegisterListener(ILensFlareChangeElementListener* pListener)
{
	if (pListener)
		m_LensFlaresElementListeners.push_back(pListener);
}

void CLensFlareElementTree::UnregisterListener(ILensFlareChangeElementListener* pListener)
{
	stl::find_and_erase(m_LensFlaresElementListeners, pListener);
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::GetElement(int index) const
{
	return index >= 0 && index < static_cast<int>(m_LensFlareElements.size()) ? m_LensFlareElements[index] : nullptr;
}

void CLensFlareElementTree::UpdateLensFlareItem(CLensFlareItem* pLensFlareItem)
{
	ClearElementList();

	if (pLensFlareItem == NULL)
		return;

	if (pLensFlareItem->GetOptics() == NULL)
		return;

	m_pLensFlareItem = pLensFlareItem;
	UpdateLensFlareElementsRecusively(m_pLensFlareItem->GetOptics());

}

void CLensFlareElementTree::ClearElementList()
{
	m_LensFlareElements.clear();
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::FindRootElement() const
{
	for (int i = 0, iElementSize(m_LensFlareElements.size()); i < iElementSize; ++i)
	{
		if (m_LensFlareElements[i]->GetOpticsElement()->GetType() == eFT_Root)
			return m_LensFlareElements[i];
	}
	return NULL;
}

int CLensFlareElementTree::FindElementIndexByOptics(IOpticsElementBasePtr pOptics) const
{
	for (int i = 0, iElementSize(m_LensFlareElements.size()); i < iElementSize; ++i)
	{
		if (m_LensFlareElements[i]->GetOpticsElement() == pOptics)
			return i;
	}
	return -1;
}

void CLensFlareElementTree::AddLensElementRecursively(QTreeWidgetItem* pParent, IOpticsElementBasePtr pOptics)
{
	if (pOptics == NULL)
		return;

	const QString shortName = QString::fromLocal8Bit(LensFlareUtil::GetShortName(pOptics->GetName()).c_str());
	QTreeWidgetItem* pItem = InsertItem(shortName, 2, 3, pParent);
	if (!pItem)
		return;

	int nIndex = FindElementIndexByOptics(pOptics);
	if (nIndex == -1)
		return;

	SetItemData(pItem, static_cast<quintptr>(nIndex));
	SetCheck(pItem, m_LensFlareElements[nIndex]->IsEnable());

	for (int i = 0, iChildCount(pOptics->GetElementCount()); i < iChildCount; ++i)
	{
		IOpticsElementBasePtr pChild = pOptics->GetElementAt(i);
		if (pChild == NULL)
			continue;
		AddLensElementRecursively(pItem, pChild);
	}
}

void CLensFlareElementTree::Reload()
{
	m_reloading = true;
	DeleteAllItems();

	CLensFlareElement::LensFlareElementPtr pRootElement = FindRootElement();
	if (pRootElement == NULL)
	{
		m_reloading = false;
		return;
	}

	IOpticsElementBasePtr pRootOptics = pRootElement->GetOpticsElement();
	if (pRootOptics == NULL)
	{
		m_reloading = false;
		return;
	}

	AddLensElementRecursively(NULL, pRootOptics);

	expandAll();
	m_reloading = false;
}

IOpticsElementBasePtr CLensFlareElementTree::GetOpticsElement() const
{
	return m_pLensFlareItem->GetOptics();
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::AddAtomicElement(EFlareType flareType, IOpticsElementBasePtr pParent)
{
	IOpticsElementBasePtr pNewOptics = gEnv->pOpticsManager->Create(flareType);
	if (pNewOptics == NULL)
		return NULL;
	CLensFlareElement::LensFlareElementPtr pElement = AddElement(pNewOptics, pParent);
	if (pElement == NULL)
		return false;
	pParent->AddElement(pNewOptics);
	return pElement;
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::InsertAtomicElement(int nIndex, EFlareType flareType, IOpticsElementBasePtr pParent)
{
	if (pParent == NULL)
		return NULL;

	IOpticsElementBasePtr pNewOptics = gEnv->pOpticsManager->Create(flareType);
	if (pNewOptics == NULL)
		return NULL;

	if (nIndex < 0)
		return NULL;

	CLensFlareElement::LensFlareElementPtr pElement = AddElement(pNewOptics, pParent);
	if (pElement == NULL)
		return false;

	pParent->InsertElement(nIndex, pNewOptics);

	return pElement;
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::AddElement(IOpticsElementBasePtr pOptics, IOpticsElementBasePtr pParent)
{
	if (pOptics == NULL)
		return NULL;

	CLensFlareElement::LensFlareElementPtr pLensFlareElement = NULL;

	if (pParent == NULL)
	{
		if (pOptics->GetType() != eFT_Root)
		{
			assert(0 && "CFlareManager::AddItem() - pOptics must be a root optics if the parent doesn't exist.");
			return NULL;
		}
		pLensFlareElement = CreateElement(pOptics);
	}
	else
	{
		if (!LensFlareUtil::IsGroup(pParent->GetType()))
			return NULL;

		CLensFlareElement::LensFlareElementPtr pParentElement = FindLensFlareElement(pParent);
		if (pParentElement == NULL)
			return NULL;

		string fullElementName;
		if (!pParentElement->GetName(fullElementName))
			return NULL;
		if (!fullElementName.IsEmpty())
			fullElementName += ".";
		fullElementName += LensFlareUtil::GetShortName(pOptics->GetName()).MakeLower();

		string validName;
		MakeValidElementName(fullElementName, validName);
		pOptics->SetName(validName);

		pLensFlareElement = CreateElement(pOptics);
	}

	if (LensFlareUtil::IsGroup(pOptics->GetType()))
	{
		for (int i = 0, iElementCount(pOptics->GetElementCount()); i < iElementCount; ++i)
			AddElement(pOptics->GetElementAt(i), pOptics);
	}

	GetIEditorImpl()->GetLensFlareManager()->Modified();
	if (m_pLensFlareItem)
		m_pLensFlareItem->UpdateLights();

	return pLensFlareElement;
}

bool CLensFlareElementTree::AddElement(EFlareType flareType)
{
	CLensFlareElement* pSelectedElement = GetCurrentLensFlareElement();
	if (pSelectedElement == NULL)
		return false;

	CLensFlareElement::LensFlareElementPtr pNewElement = NULL;

	if (!LensFlareUtil::IsGroup(pSelectedElement->GetOpticsType()))
	{
		QTreeWidgetItem* pCurrentItem = GetSelectedItem();
		if (!pCurrentItem)
			return false;

		QTreeWidgetItem* pParentItem = GetParentItem(pCurrentItem);
		CLensFlareElement* pParentElement = GetLensFlareElement(pParentItem);
		if (pParentElement == NULL)
			return false;

		if (!LensFlareUtil::IsGroup(pParentElement->GetOpticsType()))
			return false;

		IOpticsElementBasePtr pSelectedOptics = pSelectedElement->GetOpticsElement();
		IOpticsElementBasePtr pParentOptics = pParentElement->GetOpticsElement();
		if (!pSelectedOptics || !pParentOptics)
			return false;

		int nIndex = LensFlareUtil::FindOpticsIndexUnderParentOptics(pSelectedElement->GetOpticsElement(), pParentElement->GetOpticsElement());
		if (nIndex != -1)
			pNewElement = InsertAtomicElement(nIndex, flareType, pParentOptics);
	}
	else
	{
		IOpticsElementBasePtr pSelectedOptics = pSelectedElement->GetOpticsElement();
		if (pSelectedOptics == NULL)
			return false;
		pNewElement = InsertAtomicElement(0, flareType, pSelectedOptics);
	}

	if (!pNewElement)
		return false;

	Reload();
	SelectTreeItemByLensFlareElement(pNewElement);
	CallChangeListeners();
	if (m_pLensFlareItem)
		m_pLensFlareItem->UpdateLights();
	return true;
}

void CLensFlareElementTree::StoreUndo(const string& undoDescription)
{
	if (CUndo::IsRecording())
	{
		if (undoDescription.empty())
			CUndo::Record(new CUndoLensFlareItem(GetLensFlareItem()));
		else
			CUndo::Record(new CUndoLensFlareItem(GetLensFlareItem(), undoDescription.c_str()));
	}
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::FindLensFlareElement(IOpticsElementBasePtr pElement) const
{
	for (size_t i = 0, iLensElementsSize(m_LensFlareElements.size()); i < iLensElementsSize; ++i)
	{
		if (m_LensFlareElements[i]->GetOpticsElement() == pElement)
			return m_LensFlareElements[i];
	}
	return NULL;
}

void CLensFlareElementTree::MakeValidElementName(const string& seedName, string& outValidName) const
{
	if (!IsExistElement(seedName))
	{
		outValidName = seedName;
		return;
	}

	int counter = 0;
	do
	{
		string numberString;
		numberString.Format("%d", counter);
		string candidateName = seedName + numberString;
		if (!IsExistElement(candidateName))
		{
			outValidName = candidateName;
			return;
		}
	}
	while (++counter < 100000); // prevent from infinite loop
}

bool CLensFlareElementTree::IsExistElement(const string& name) const
{
	for (size_t i = 0, iLensElementSize(m_LensFlareElements.size()); i < iLensElementSize; ++i)
	{
		string flareName;
		if (!m_LensFlareElements[i]->GetName(flareName))
			continue;
		if (!stricmp(flareName.GetString(), name.GetString()))
			return true;
	}
	return false;
}

void CLensFlareElementTree::UpdateLensFlareElementsRecusively(IOpticsElementBasePtr pOptics)
{
	if (pOptics == NULL)
		return;

	CLensFlareElement::LensFlareElementPtr pElement = CreateElement(pOptics);
	assert(pElement);
	pElement->SetOpticsElement(pOptics);

	for (int i = 0, iCount(pOptics->GetElementCount()); i < iCount; i++)
		UpdateLensFlareElementsRecusively(pOptics->GetElementAt(i));
}

QTreeWidgetItem* CLensFlareElementTree::InsertElementToTree(int nIndex, QTreeWidgetItem* pParent)
{
	if (nIndex < 0 || nIndex >= m_LensFlareElements.size())
		return NULL;
	CLensFlareElement* pElement = m_LensFlareElements[nIndex];
	if (pElement == NULL)
		return NULL;
	string shortName;
	if (!pElement->GetShortName(shortName))
		return NULL;
	QTreeWidgetItem* pItem = InsertItem(QString::fromLocal8Bit(shortName.c_str()), 2, 3, pParent);
	if (!pItem)
		return NULL;
	SetItemData(pItem, static_cast<quintptr>(nIndex));
	SetCheck(pItem, pElement->IsEnable());
	return pItem;
}

void CLensFlareElementTree::OnInternalVariableChange(IVariable* pVar)
{
	CLensFlareElement::LensFlareElementPtr pCurrentElement = GetCurrentLensFlareElement();
	if (pCurrentElement == NULL)
		return;
	pCurrentElement->OnInternalVariableChange(pVar);
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::GetCurrentLensFlareElement() const
{
	return GetLensFlareElement(GetSelectedItem());
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::GetLensFlareElement(QTreeWidgetItem* pItem) const
{
	if (!pItem)
		return NULL;
	int nItemIndex = static_cast<int>(GetItemData(pItem));
	if (nItemIndex < 0 || nItemIndex >= m_LensFlareElements.size())
		return NULL;
	return m_LensFlareElements[nItemIndex];
}

void CLensFlareElementTree::SelectTreeItemByLensFlareElement(const CLensFlareElement* pElement)
{
	if (pElement == NULL)
		return;

	// Select an item in tree ctrl.
	QTreeWidgetItemIterator iterator(const_cast<CLensFlareElementTree*>(this));
	while (*iterator)
	{
		QTreeWidgetItem* pVisibleItem = *iterator;
		int nItemIndex = static_cast<int>(GetItemData(pVisibleItem));
		CLensFlareElement::LensFlareElementPtr pLensFlareElement = m_LensFlareElements[nItemIndex];
		if (pElement == pLensFlareElement)
		{
			SelectItem(pVisibleItem);
			break;
		}
		++iterator;
	}
}

void CLensFlareElementTree::StartEditItem(QTreeWidgetItem* pItem)
{
	if (!pItem)
		return;
	setFocus();
	EditLabel(pItem);
}

void CLensFlareElementTree::contextMenuEvent(QContextMenuEvent* pEvent)
{
	QTreeWidgetItem* pItem = itemAt(pEvent->pos());
	CLensFlareElement* pElement = GetLensFlareElement(pItem);
	if (pElement)
		SelectTreeItemByLensFlareElement(pElement);
	CallChangeListeners();

	QMenu menu(this);
	menu.addAction(tr("Add Group"), this, &CLensFlareElementTree::OnAddGroup);
	menu.addSeparator();
	menu.addAction(tr("Copy"), this, &CLensFlareElementTree::OnCopy);
	QAction* pCut = menu.addAction(tr("Cut"), this, &CLensFlareElementTree::OnCut);
	pCut->setEnabled(pItem && pItem->parent());
	menu.addAction(tr("Paste"), this, &CLensFlareElementTree::OnPaste);
	menu.addAction(tr("Clone"), this, &CLensFlareElementTree::OnClone);
	menu.addSeparator();
	menu.addAction(tr("Rename\tF2"), this, &CLensFlareElementTree::OnRenameItem);
	menu.addAction(tr("Delete\tDel"), this, &CLensFlareElementTree::OnRemoveItem);
	menu.addAction(tr("Delete All"), this, &CLensFlareElementTree::OnRemoveAll);
	menu.addSeparator();
	menu.addAction(tr("Up"), this, &CLensFlareElementTree::OnItemUp);
	menu.addAction(tr("Down"), this, &CLensFlareElementTree::OnItemDown);
	menu.exec(pEvent->globalPos());
}

void CLensFlareElementTree::OnCurrentItemChanged(QTreeWidgetItem*, QTreeWidgetItem* pPrevious)
{
	if (pPrevious)
		ElementChanged(GetLensFlareElement(pPrevious));
	CallChangeListeners();
}

void CLensFlareElementTree::ElementChanged(CLensFlareElement* pPrevLensFlareElement)
{
	if (!pPrevLensFlareElement)
		return;
	string itemName;
	if (pPrevLensFlareElement->GetName(itemName))
	{
		if (CUndo::IsRecording())
			CUndo::Record(new CUndoLensFlareElementSelection(GetLensFlareItem(), itemName));
	}
}

void CLensFlareElementTree::EnableElement(CLensFlareElement* pLensFlareElement, bool bEnable)
{
	StoreUndo();
	pLensFlareElement->SetEnable(bEnable);
}

void CLensFlareElementTree::OnItemChanged(QTreeWidgetItem* pItem)
{
	if (m_reloading || !pItem)
		return;

	CLensFlareElement* pLensFlareElement = GetLensFlareElement(pItem);
	if (!pLensFlareElement)
		return;

	const bool enabled = pItem->checkState(0) == Qt::Checked;
	if (enabled != pLensFlareElement->IsEnable())
	{
		CUndo undo("Update an enable checkbox for tree ctrl.");
		EnableElement(pLensFlareElement, enabled);
		CallChangeListeners();
	}

	string currentShortName;
	pLensFlareElement->GetShortName(currentShortName);
	const string editedName = pItem->text(0).toLocal8Bit().constData();
	if (editedName == currentShortName)
		return;

	if (editedName.empty() || editedName.find('.') != string::npos || IsExistElement(editedName))
	{
		const QSignalBlocker blocker(this);
		pItem->setText(0, QString::fromLocal8Bit(currentShortName.c_str()));
		CQuestionDialog::SWarning(tr("Warning"), editedName.find('.') != string::npos
			? tr("The name must not contain '.'.") : tr("The identical name exists in the database."));
		return;
	}

	CUndo undo("Rename library item");
	string previousName;
	if (pLensFlareElement->GetName(previousName))
	{
		const int offset = previousName.ReverseFind('.');
		const string parentName = offset < 0 ? string() : previousName.Left(offset + 1);
		if (pItem == GetRootItem())
		{
			auto* pEditor = CLensFlareEditor::GetLensFlareEditor();
			auto* pLensFlareItem = pEditor ? pEditor->GetSelectedLensFlareItem() : nullptr;
			const string candidateName = pLensFlareItem ? LensFlareUtil::ReplaceLastName(pLensFlareItem->GetName(), editedName) : string();
			if (!pLensFlareItem || pEditor->IsExistTreeItem(candidateName, true))
			{
				const QSignalBlocker blocker(this);
				pItem->setText(0, QString::fromLocal8Bit(currentShortName.c_str()));
				CQuestionDialog::SWarning(tr("Warning"), tr("Renaming is not possible."));
				return;
			}
			pEditor->RenameLensFlareItem(pLensFlareItem, pLensFlareItem->GetGroupName(), editedName);
		}
		RenameElement(pLensFlareElement, parentName + editedName);
		CallChangeListeners();
		GetIEditorImpl()->GetLensFlareManager()->Modified();
	}
}

void CLensFlareElementTree::RenameElement(CLensFlareElement* pLensFlareElement, const string& newName)
{
	StoreUndo();
	if (IOpticsElementBasePtr pOptics = pLensFlareElement->GetOpticsElement())
	{
		pOptics->SetName(newName);
		LensFlareUtil::UpdateOpticsName(pOptics);
	}
}

XmlNodeRef CLensFlareElementTree::CreateXML(const char* type) const
{
	std::vector<LensFlareUtil::SClipboardData> clipboardData;
	if (GetClipboardList(type, clipboardData))
		return LensFlareUtil::CreateXMLFromClipboardData(type, "", false, clipboardData);
	return NULL;
}

void CLensFlareElementTree::UpdateClipboard(const char* type, bool bPasteAtSameLevel)
{
	std::vector<LensFlareUtil::SClipboardData> clipboardData;
	if (GetClipboardList(type, clipboardData))
		LensFlareUtil::UpdateClipboard(type, "", bPasteAtSameLevel, clipboardData);
}

bool CLensFlareElementTree::GetClipboardList(const char* type, std::vector<LensFlareUtil::SClipboardData>& outList) const
{
	CLensFlareElement::LensFlareElementPtr pElement = GetCurrentLensFlareElement();
	if (pElement == NULL)
		return false;
	string name;
	if (!pElement->GetName(name))
		return false;

	CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (pEditor == NULL)
		return false;

	CLensFlareItem* pLensFlareItem = pEditor->GetSelectedLensFlareItem();
	if (pLensFlareItem == NULL)
		return false;

	outList.push_back(LensFlareUtil::SClipboardData(LENSFLARE_ELEMENT_TREE, pLensFlareItem->GetFullName(), name));

	return true;
}

void CLensFlareElementTree::OnAddGroup()
{
	CUndo undo("Add library item");
	AddElement(eFT_Group);
	GetIEditorImpl()->GetLensFlareManager()->Modified();
}

void CLensFlareElementTree::OnCopy()
{
	UpdateClipboard(FLARECLIPBOARDTYPE_COPY, false);
}

void CLensFlareElementTree::OnCut()
{
	Cut(false);
}

void CLensFlareElementTree::Cut(bool bPasteAtSameLevel)
{
	UpdateClipboard(FLARECLIPBOARDTYPE_CUT, bPasteAtSameLevel);
}

void CLensFlareElementTree::OnPaste()
{
	CClipboard clipboard;
	if (clipboard.IsEmpty())
		return;

	XmlNodeRef xmlNode = clipboard.Get();
	if (xmlNode == NULL)
		return;

	CUndo undo("Copy/Cut & Paste library item");
	Paste(xmlNode);
}

void CLensFlareElementTree::Paste(XmlNodeRef xmlNode)
{
	CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (pEditor == NULL)
		return;

	string type;
	xmlNode->getAttr("Type", type);

	bool bPasteAtSameLevel = false;
	xmlNode->getAttr("PasteAtSameLevel", bPasteAtSameLevel);

	QTreeWidgetItem* pParentItem = nullptr;
	QTreeWidgetItem* pSelectedTreeItem = GetSelectedItem();
	if (!pSelectedTreeItem)
		return;

	IOpticsElementBasePtr pSelectedOptics = GetOpticsElementByTreeItem(pSelectedTreeItem);
	if (pSelectedOptics == NULL)
		return;

	CLensFlareItem* pSelectedLensFlareItem = pEditor->GetSelectedLensFlareItem();
	if (!pSelectedLensFlareItem)
		return;

	if (!LensFlareUtil::IsGroup(pSelectedOptics->GetType()))
	{
		pParentItem = GetParentItem(pSelectedTreeItem);
	}
	else
	{
		if (bPasteAtSameLevel)
			pParentItem = GetParentItem(pSelectedTreeItem);
		else
			pParentItem = pSelectedTreeItem;
	}

	if (!pParentItem)
		return;

	IOpticsElementBasePtr pParentOptics = GetOpticsElementByTreeItem(pParentItem);
	if (pParentOptics == NULL)
		return;

	for (int i = 0, iChildCount(xmlNode->getChildCount()); i < iChildCount; ++i)
	{
		LensFlareUtil::SClipboardData clipboardData;
		clipboardData.FillThisFromXmlNode(xmlNode->getChild(i));

		if (clipboardData.m_LensFlareFullPath == GetLensFlareItem()->GetFullName() && clipboardData.m_From == LENSFLARE_ITEM_TREE)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "[%s] lens item can be pasted into the same item", clipboardData.m_LensFlareFullPath);
			continue;
		}

		IOpticsElementBasePtr pSourceOptics = pEditor->FindOptics(clipboardData.m_LensFlareFullPath, clipboardData.m_LensOpticsPath);
		if (pSourceOptics == NULL)
			continue;

		CLensFlareItem* pSourceLensFlareItem = (CLensFlareItem*)GetIEditorImpl()->GetLensFlareManager()->FindItemByName(clipboardData.m_LensFlareFullPath);
		if (pSourceLensFlareItem == NULL)
			continue;

		if (type == FLARECLIPBOARDTYPE_CUT)
		{
			if (pSelectedLensFlareItem->GetFullName() == clipboardData.m_LensFlareFullPath && LensFlareUtil::FindOptics(pSourceOptics, pSelectedOptics->GetName()))
			{
				CQuestionDialog::SWarning(tr("Warning"), tr("You can't paste this item here."));
				return;
			}
		}

		// if the copied optics type is root, the type should be converted to group type.
		bool bForceConvertType = false;
		if (pSourceOptics->GetType() == eFT_Root)
			bForceConvertType = true;

		IOpticsElementBasePtr pNewOptics = LensFlareUtil::CreateOptics(pSourceOptics, bForceConvertType);
		if (pNewOptics == NULL)
			return;

		if (type == FLARECLIPBOARDTYPE_CUT)
		{
			if (pSourceLensFlareItem == pSelectedLensFlareItem)
			{
				CLensFlareElement::LensFlareElementList removedElements;
				GatherItemsRecusively(GetTreeItemByOpticsElement(pSourceOptics), removedElements);
				DeleteOnesInElementList(removedElements);
			}
			else if (clipboardData.m_From == LENSFLARE_ITEM_TREE)
			{
				CLensFlareLibrary* pLibrary = pEditor->GetCurrentLibrary();
				if (pLibrary)
				{
					string lensFlareFullName = m_pLensFlareItem ? m_pLensFlareItem->GetFullName() : "";
					pLibrary->RemoveItem(pSourceLensFlareItem);
					pEditor->ReloadItems();
					pSourceLensFlareItem->UpdateLights();
					pEditor->UpdateLensOpticsNames(pSourceLensFlareItem->GetFullName(), "");
					if (!lensFlareFullName.IsEmpty())
						pEditor->SelectItemByName(lensFlareFullName);
				}
			}
			LensFlareUtil::RemoveOptics(pSourceOptics);
		}

		// The children optics items were already added in a creation phase so we don't need to update the optics object.
		CLensFlareElement::LensFlareElementPtr pNewElement = AddElement(pNewOptics, pParentOptics);
		assert(pNewElement);
		if (!pNewElement)
			return;
		if (pParentItem == pSelectedTreeItem)
		{
			pParentOptics->InsertElement(0, pNewOptics);
		}
		else
		{
			int nInsertedPos = LensFlareUtil::FindOpticsIndexUnderParentOptics(pSelectedOptics, pParentOptics);
			if (nInsertedPos >= pParentOptics->GetElementCount() || nInsertedPos == -1)
				pParentOptics->AddElement(pNewOptics);
			else
				pParentOptics->InsertElement(nInsertedPos, pNewOptics);
		}

		LensFlareUtil::UpdateOpticsName(pNewOptics);
		Reload();
		SelectTreeItemByLensFlareElement(pNewElement);
		CallChangeListeners();
		pSelectedLensFlareItem->UpdateLights();
	}
}

void CLensFlareElementTree::GatherItemsRecusively(QTreeWidgetItem* pItem, CLensFlareElement::LensFlareElementList& outList)
{
	if (!pItem)
		return;

	int nIndex = static_cast<int>(GetItemData(pItem));
	CLensFlareElement* pElement = GetElement(nIndex);
	if (pElement)
		outList.push_back(pElement);

	QTreeWidgetItem* pChildItem = GetChildItem(pItem);
	while (pChildItem)
	{
		GatherItemsRecusively(pChildItem, outList);
		pChildItem = GetNextSiblingItem(pChildItem);
	}
}

void CLensFlareElementTree::DeleteOnesInElementList(CLensFlareElement::LensFlareElementList& elementList)
{
	CLensFlareElement::LensFlareElementList::iterator ii = m_LensFlareElements.begin();

	for (; ii != m_LensFlareElements.end(); )
	{
		bool bErased(false);
		for (int i = 0, elementListSize(elementList.size()); i < elementListSize; ++i)
		{
			if (elementList[i] == *ii)
			{
				ii = m_LensFlareElements.erase(ii);
				bErased = true;
				break;
			}
		}
		if (bErased == false)
			++ii;
	}

	GetIEditorImpl()->GetLensFlareManager()->Modified();
	if (m_pLensFlareItem)
		m_pLensFlareItem->UpdateLights();
}

void CLensFlareElementTree::OnClone()
{
	OnCopy();
	OnPaste();
}

void CLensFlareElementTree::OnRenameItem()
{
	StartEditItem(GetSelectedItem());
}

void CLensFlareElementTree::OnRemoveItem()
{
	QTreeWidgetItem* pItem = GetSelectedItem();
	if (!pItem)
		return;

	// A root item must not be removed.
	if (!GetParentItem(pItem))
		return;

	CLensFlareElement::LensFlareElementPtr pCurrentElement = GetLensFlareElement(pItem);
	if (pCurrentElement == NULL)
		return;

	string name;
	pCurrentElement->GetName(name);

	const QString question = tr("Delete %1?").arg(QString::fromLocal8Bit(name.c_str()));
	if (CQuestionDialog::SQuestion(tr("Delete Confirmation"), question) == QDialogButtonBox::Yes)
	{
		CUndo undo("Remove an optics element");
		QTreeWidgetItem* pNextItem = GetNextSiblingItem(pItem);
		RemoveElement(pItem);
		SelectItem(pNextItem);
		CallChangeListeners();
		if (m_pLensFlareItem)
			m_pLensFlareItem->UpdateLights();
		Reload();
	}
}

void CLensFlareElementTree::OnRemoveAll()
{
	CUndo undo("Remove All in FlareTreeCtrl");

	if (CQuestionDialog::SQuestion(tr("Delete Confirmation"), tr("Do you want to delete all elements?")) == QDialogButtonBox::Yes)
	{
		RemoveAllElements();
		UpdateLensFlareItem(m_pLensFlareItem);
		Reload();
		if (m_pLensFlareItem)
			m_pLensFlareItem->UpdateLights();

		GetIEditorImpl()->GetLensFlareManager()->Modified();
	}
}

void CLensFlareElementTree::RemoveAllElements()
{
	CLensFlareElement::LensFlareElementPtr pElement = GetLensFlareElement(GetRootItem());
	if (pElement == NULL)
		return;
	IOpticsElementBasePtr pOptics = pElement->GetOpticsElement();
	if (pOptics == NULL)
		return;
	StoreUndo();
	pOptics->RemoveAll();
}

void CLensFlareElementTree::OnItemUp()
{
	QTreeWidgetItem* pSelectedItem = GetSelectedItem();
	if (!pSelectedItem)
		return;

	QTreeWidgetItem* pPreviousItem = GetPrevSiblingItem(pSelectedItem);
	if (!pPreviousItem)
		return;

	pPreviousItem = GetPrevSiblingItem(pPreviousItem);

	bool bPasteAtSameLevel = true;
	if (!pPreviousItem)
	{
		bPasteAtSameLevel = false;
		pPreviousItem = GetParentItem(pSelectedItem);
	}

	if (pPreviousItem)
	{
		Cut(bPasteAtSameLevel);
		SelectItem(pPreviousItem);
		OnPaste();
	}
}

void CLensFlareElementTree::OnItemDown()
{
	QTreeWidgetItem* pSelectedItem = GetSelectedItem();
	if (!pSelectedItem)
		return;

	QTreeWidgetItem* pNextItem = GetNextSiblingItem(pSelectedItem);
	if (pNextItem)
	{
		Cut(true);
		SelectItem(pNextItem);
		OnPaste();
	}
}

IOpticsElementBasePtr CLensFlareElementTree::GetOpticsElementByTreeItem(QTreeWidgetItem* pItem) const
{
	if (!pItem)
		return NULL;

	int nIndex = static_cast<int>(GetItemData(pItem));
	CLensFlareElement::LensFlareElementPtr pElement = GetElement(nIndex);

	if (pElement == NULL)
		return NULL;

	return pElement->GetOpticsElement();
}

QTreeWidgetItem* CLensFlareElementTree::GetTreeItemByOpticsElement(const IOpticsElementBasePtr pOptics) const
{
	QTreeWidgetItemIterator iterator(const_cast<CLensFlareElementTree*>(this));
	while (*iterator)
	{
		QTreeWidgetItem* pItem = *iterator;
		CLensFlareElement::LensFlareElementPtr pElement = GetElement(static_cast<int>(GetItemData(pItem)));
		if (pElement)
		{
			if (pElement->GetOpticsElement() == pOptics)
				return pItem;
		}
		++iterator;
	}

	return NULL;
}

void CLensFlareElementTree::RemoveElement(QTreeWidgetItem* pItem)
{
	StoreUndo();
	IOpticsElementBasePtr pOptics = GetOpticsElementByTreeItem(pItem);
	if (pOptics)
		LensFlareUtil::RemoveOptics(pOptics);
	CLensFlareElement::LensFlareElementList removedElementList;
	GatherItemsRecusively(pItem, removedElementList);
	DeleteOnesInElementList(removedElementList);
}

void CLensFlareElementTree::SelectTreeItemByName(const string& name)
{
	QTreeWidgetItemIterator iterator(this);
	while (*iterator)
	{
		QTreeWidgetItem* pVisibleItem = *iterator;
		int nItemIndex = static_cast<int>(GetItemData(pVisibleItem));
		CLensFlareElement::LensFlareElementPtr pElement = GetElement(nItemIndex);
		string flareName;
		if (pElement->GetName(flareName))
		{
			if (flareName == name)
			{
				SelectItem(pVisibleItem);
				break;
			}
		}
		++iterator;
	}
}

void CLensFlareElementTree::SelectTreeItemByCursorPos(bool* pOutChanged)
{
	QTreeWidgetItem* pOldItem = GetSelectedItem();
	QTreeWidgetItem* pItem = LensFlareUtil::GetTreeItemByHitTest(*this);
	if (!pItem)
		return;
	if (pOutChanged)
		*pOutChanged = pOldItem != pItem;
	SelectItem(pItem);
}

void CLensFlareElementTree::OnLensFlareChangeItem(CLensFlareItem* pLensFlareItem)
{
	if (pLensFlareItem)
		UpdateLensFlareItem(pLensFlareItem);
	else
		ClearElementList();
	Reload();
}

void CLensFlareElementTree::OnLensFlareDeleteItem(CLensFlareItem* pLensFlareItem)
{
}

void CLensFlareElementTree::CallChangeListeners()
{
	CLensFlareElement* pElement = GetCurrentLensFlareElement();
	for (int i = 0, iSize(m_LensFlaresElementListeners.size()); i < iSize; ++i)
		m_LensFlaresElementListeners[i]->OnLensFlareChangeElement(pElement);
}

CLensFlareElement::LensFlareElementPtr CLensFlareElementTree::CreateElement(IOpticsElementBasePtr pOptics)
{
	StoreUndo();
	_smart_ptr<CLensFlareElement> pElement = new CLensFlareElement;
	m_LensFlareElements.push_back(pElement);
	pElement->SetOpticsElement(pOptics);
	return pElement;
}

void CLensFlareElementTree::startDrag(Qt::DropActions)
{
	if (!currentItem())
		return;

	const bool copy = QGuiApplication::keyboardModifiers().testFlag(Qt::ControlModifier);
	XmlNodeRef xmlNode = CreateXML(copy ? FLARECLIPBOARDTYPE_COPY : FLARECLIPBOARDTYPE_CUT);
	if (!xmlNode)
		return;
	LensFlareUtil::BeginDragDrop(*this, viewport()->mapFromGlobal(QCursor::pos()), xmlNode);
}

void CLensFlareElementTree::mouseMoveEvent(QMouseEvent* pEvent)
{
	LensFlareUtil::MoveDragDrop(*this, pEvent->pos(), [this](QTreeWidgetItem* pItem, const QPoint& globalPos)
	{
		UpdateLensFlareElement(pItem, globalPos);
	});
	CLensFlareTreeWidget::mouseMoveEvent(pEvent);
}

void CLensFlareElementTree::mouseReleaseEvent(QMouseEvent* pEvent)
{
	LensFlareUtil::EndDragDrop(*this, pEvent->pos(), [this](XmlNodeRef xmlNode, const QPoint& globalPos)
	{
		Drop(xmlNode, globalPos);
	});
	CLensFlareTreeWidget::mouseReleaseEvent(pEvent);
}

void CLensFlareElementTree::mousePressEvent(QMouseEvent* pEvent)
{
	CUndo undo("Changed Lens flares element");
	CLensFlareTreeWidget::mousePressEvent(pEvent);
}

void CLensFlareElementTree::keyPressEvent(QKeyEvent* pEvent)
{
	CUndo undo("Changed Lens flares element");
	if (pEvent->key() == Qt::Key_F2)
		OnRenameItem();
	else if (pEvent->key() == Qt::Key_Delete)
		OnRemoveItem();
	else
		CLensFlareTreeWidget::keyPressEvent(pEvent);
}

void CLensFlareElementTree::UpdateLensFlareElement(QTreeWidgetItem*, const QPoint& screenPos)
{
	CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (!pEditor)
		return;

	if (pEditor->IsPointInLensFlareElementTree(screenPos))
	{
		SelectTreeItemByCursorPos();
	}
	else if (pEditor->IsPointInLensFlareItemTree(screenPos))
	{
		pEditor->GetLensFlareItemTree()->UpdateDraggingFromOtherWindow();
	}
}

void CLensFlareElementTree::Drop(XmlNodeRef xmlNode, const QPoint& screenPos)
{
	if (xmlNode == NULL)
		return;

	CLensFlareEditor* pEditor = CLensFlareEditor::GetLensFlareEditor();
	if (!pEditor)
		return;

	if (pEditor->IsPointInLensFlareElementTree(screenPos))
	{
		SelectTreeItemByCursorPos();
		CUndo undo("Copy/Cut & Paste library item");
		Paste(xmlNode);
	}
	else if (pEditor->IsPointInLensFlareItemTree(screenPos))
	{
		CUndo undo("Copy/Cut & Paste library item");
		pEditor->Paste(xmlNode);
	}
}

void CLensFlareElementTree::UpdateDraggingFromOtherWindow()
{
	bool bChanged(false);
	SelectTreeItemByCursorPos(&bChanged);
	if (bChanged)
		RedrawWindow();
}
