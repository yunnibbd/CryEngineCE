// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "ILensFlareListener.h"
#include "LensFlareElement.h"
#include "LensFlareTreeWidget.h"
#include "LensFlareUtil.h"

class CLensFlareItem;

class CLensFlareElementTree final : public CLensFlareTreeWidget, public ILensFlareChangeItemListener
{
public:
	explicit CLensFlareElementTree(QWidget* pParent = nullptr);
	~CLensFlareElementTree() override;

	void RegisterListener(ILensFlareChangeElementListener* pListener);
	void UnregisterListener(ILensFlareChangeElementListener* pListener);

	IOpticsElementBasePtr GetOpticsElement() const;
	CLensFlareItem* GetLensFlareItem() const { return m_pLensFlareItem; }

	CLensFlareElement::LensFlareElementPtr AddAtomicElement(EFlareType flareType, IOpticsElementBasePtr pParent);
	CLensFlareElement::LensFlareElementPtr InsertAtomicElement(int index, EFlareType flareType, IOpticsElementBasePtr pParent);
	CLensFlareElement::LensFlareElementPtr AddElement(IOpticsElementBasePtr pOptics, IOpticsElementBasePtr pParent);
	bool AddElement(EFlareType flareType);

	CLensFlareElement::LensFlareElementPtr GetElement(int index) const;
	int GetElementCount() const { return static_cast<int>(m_LensFlareElements.size()); }
	CLensFlareElement::LensFlareElementPtr FindLensFlareElement(IOpticsElementBasePtr pElement) const;
	void MakeValidElementName(const string& seedName, string& outValidName) const;
	bool IsExistElement(const string& name) const;
	void StartEditItem(QTreeWidgetItem* pItem);

	void OnInternalVariableChange(IVariable* pVar);
	CLensFlareElement::LensFlareElementPtr GetCurrentLensFlareElement() const;
	CLensFlareElement::LensFlareElementPtr GetLensFlareElement(QTreeWidgetItem* pItem) const;
	void SelectTreeItemByLensFlareElement(const CLensFlareElement* pElement);
	void UpdateProperty();
	void UpdateClipboard(const char* type, bool pasteAtSameLevel);
	void GatherItemsRecusively(QTreeWidgetItem* pItem, CLensFlareElement::LensFlareElementList& outList);
	IOpticsElementBasePtr GetOpticsElementByTreeItem(QTreeWidgetItem* pItem) const;
	QTreeWidgetItem* GetTreeItemByOpticsElement(IOpticsElementBasePtr pOptics) const;
	void InvalidateLensFlareItem() { m_pLensFlareItem = nullptr; }

	void SelectTreeItemByName(const string& name);
	void SelectTreeItemByCursorPos(bool* pOutChanged = nullptr);
	void Paste(XmlNodeRef xmlNode);
	void UpdateLensFlareElement(QTreeWidgetItem* pSelectedItem, const QPoint& screenPos);
	void Drop(XmlNodeRef xmlNode, const QPoint& screenPos);
	void UpdateDraggingFromOtherWindow();

protected:
	void contextMenuEvent(QContextMenuEvent* pEvent) override;
	void keyPressEvent(QKeyEvent* pEvent) override;
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;
	void startDrag(Qt::DropActions supportedActions) override;

private:
	void UpdateLensFlareItem(CLensFlareItem* pLensFlareItem);
	void ClearElementList();
	void DeleteOnesInElementList(CLensFlareElement::LensFlareElementList& elementList);
	void Reload();
	void OnLensFlareChangeItem(CLensFlareItem* pLensFlareItem) override;
	void OnLensFlareDeleteItem(CLensFlareItem* pLensFlareItem) override;
	void CallChangeListeners();
	void OnCurrentItemChanged(QTreeWidgetItem* pCurrent, QTreeWidgetItem* pPrevious);
	void OnItemChanged(QTreeWidgetItem* pItem);
	void StoreUndo(const string& undoDescription = "");
	XmlNodeRef CreateXML(const char* type) const;
	bool GetClipboardList(const char* type, std::vector<LensFlareUtil::SClipboardData>& outList) const;
	CLensFlareElement::LensFlareElementPtr FindRootElement() const;
	int FindElementIndexByOptics(IOpticsElementBasePtr pOptics) const;
	void AddLensElementRecursively(QTreeWidgetItem* pParent, IOpticsElementBasePtr pOptics);
	CLensFlareElement::LensFlareElementPtr CreateElement(IOpticsElementBasePtr pOptics);
	void RemoveElement(QTreeWidgetItem* pItem);
	void RemoveAllElements();
	void RenameElement(CLensFlareElement* pLensFlareElement, const string& newName);
	void EnableElement(CLensFlareElement* pLensFlareElement, bool enable);
	void ElementChanged(CLensFlareElement* pPreviousLensFlareElement);
	void OnAddGroup();
	void OnCopy();
	void OnCut();
	void OnPaste();
	void OnClone();
	void OnRenameItem();
	void OnRemoveItem();
	void OnRemoveAll();
	void OnItemUp();
	void OnItemDown();
	void Cut(bool pasteAtSameLevel);
	QTreeWidgetItem* InsertElementToTree(int index, QTreeWidgetItem* pParent);
	void UpdateLensFlareElementsRecusively(IOpticsElementBasePtr pOptics);

	std::vector<ILensFlareChangeElementListener*> m_LensFlaresElementListeners;
	std::vector<CLensFlareElement::LensFlareElementPtr> m_LensFlareElements;
	CLensFlareItem* m_pLensFlareItem = nullptr;
	bool m_reloading = false;
};
