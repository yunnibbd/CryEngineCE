// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "ILensFlareListener.h"
#include <CryCore/smartptr.h>

#include <QTreeWidget>

struct CObjectEvent;
class CBaseObject;
class CEntityObject;

class CLensFlareLightEntityTree : public QTreeWidget, public ILensFlareChangeItemListener
{
public:
	explicit CLensFlareLightEntityTree(QWidget* pParent = nullptr);
	~CLensFlareLightEntityTree() override;

	void OnLensFlareDeleteItem(CLensFlareItem* pLensFlareItem) override;
	void OnLensFlareChangeItem(CLensFlareItem* pLensFlareItem) override;
	void OnObjectEvent(const std::vector<CBaseObject*>& objects, const CObjectEvent& event);

private:
	QTreeWidgetItem* FindItem(const CBaseObject* pObject) const;
	void             AddLightEntity(const CEntityObject* pEntity);
	void             OnItemDoubleClicked(QTreeWidgetItem* pItem);

	_smart_ptr<CLensFlareItem> m_pLensFlareItem;
};
