// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "LensFlareLightEntityTree.h"
#include "LensFlareEditor.h"
#include "LensFlareItem.h"
#include "LensFlareUtil.h"
#include "Objects/EntityObject.h"
#include "Objects/SelectionGroup.h"
#include "Viewport.h"
#include "IEditorImpl.h"

#include <IObjectManager.h>
#include <QVariant>

CLensFlareLightEntityTree::CLensFlareLightEntityTree(QWidget* pParent)
	: QTreeWidget(pParent)
{
	setHeaderHidden(true);
	setRootIsDecorated(false);
	setSelectionMode(QAbstractItemView::SingleSelection);
	connect(this, &QTreeWidget::itemDoubleClicked, this,
	        [this](QTreeWidgetItem* pItem, int) { OnItemDoubleClicked(pItem); });

	CLensFlareEditor::GetLensFlareEditor()->RegisterLensFlareItemChangeListener(this);
	GetIEditorImpl()->GetObjectManager()->signalObjectsChanged.Connect(this, &CLensFlareLightEntityTree::OnObjectEvent);
}

CLensFlareLightEntityTree::~CLensFlareLightEntityTree()
{
	if (CLensFlareEditor::GetLensFlareEditor())
		CLensFlareEditor::GetLensFlareEditor()->UnregisterLensFlareItemChangeListener(this);
	GetIEditorImpl()->GetObjectManager()->signalObjectsChanged.DisconnectObject(this);
}

void CLensFlareLightEntityTree::OnLensFlareChangeItem(CLensFlareItem* pLensFlareItem)
{
	clear();
	m_pLensFlareItem = pLensFlareItem;
	if (!pLensFlareItem)
		return;

	std::vector<CEntityObject*> lightEntities;
	LensFlareUtil::GetLightEntityObjects(lightEntities);
	for (const CEntityObject* pEntity : lightEntities)
		AddLightEntity(pEntity);
}

void CLensFlareLightEntityTree::OnLensFlareDeleteItem(CLensFlareItem* pLensFlareItem)
{
	if (m_pLensFlareItem == pLensFlareItem)
	{
		clear();
		m_pLensFlareItem = nullptr;
	}
}

void CLensFlareLightEntityTree::OnObjectEvent(const std::vector<CBaseObject*>& objects, const CObjectEvent& event)
{
	for (const CBaseObject* pObject : objects)
	{
		if (!pObject || !dynamic_cast<const CEntityObject*>(pObject))
			continue;

		switch (event.m_type)
		{
		case OBJECT_ON_RENAME:
			if (QTreeWidgetItem* pItem = FindItem(pObject))
				pItem->setText(0, QString::fromLocal8Bit(pObject->GetName()));
			break;
		case OBJECT_ON_DELETE:
			delete FindItem(pObject);
			break;
		case OBJECT_ON_ADD:
			AddLightEntity(static_cast<const CEntityObject*>(pObject));
			break;
		}
	}
}

QTreeWidgetItem* CLensFlareLightEntityTree::FindItem(const CBaseObject* pObject) const
{
	for (int index = 0; index < topLevelItemCount(); ++index)
	{
		QTreeWidgetItem* pItem = topLevelItem(index);
		if (reinterpret_cast<const CBaseObject*>(pItem->data(0, Qt::UserRole).value<quintptr>()) == pObject)
			return pItem;
	}
	return nullptr;
}

void CLensFlareLightEntityTree::AddLightEntity(const CEntityObject* pEntity)
{
	if (!pEntity || !m_pLensFlareItem)
		return;

	const string lensFlareName = pEntity->GetEntityPropertyString(CEntityObject::s_LensFlarePropertyName);
	const string fullName = m_pLensFlareItem->GetFullName();
	if (lensFlareName.empty() || fullName.empty() || stricmp(lensFlareName.c_str(), fullName.c_str()) != 0)
		return;

	auto* pItem = new QTreeWidgetItem(this, QStringList(QString::fromLocal8Bit(pEntity->GetName())));
	pItem->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(pEntity)));
}

void CLensFlareLightEntityTree::OnItemDoubleClicked(QTreeWidgetItem* pItem)
{
	if (!pItem)
		return;
	CBaseObject* pObject = reinterpret_cast<CBaseObject*>(pItem->data(0, Qt::UserRole).value<quintptr>());
	if (!pObject || !dynamic_cast<const CEntityObject*>(pObject))
		return;

	const CSelectionGroup* pSelection = GetIEditorImpl()->GetObjectManager()->GetSelection();
	if (pSelection && pSelection->GetCount() == 1 && pSelection->GetObject(0) == pObject)
	{
		if (CViewport* pViewport = GetIEditorImpl()->GetActiveView())
			pViewport->CenterOnSelection();
		return;
	}
	GetIEditorImpl()->GetObjectManager()->SelectObject(pObject);
}
