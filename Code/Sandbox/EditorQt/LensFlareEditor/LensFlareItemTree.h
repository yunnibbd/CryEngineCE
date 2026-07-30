// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "LensFlareTreeWidget.h"

#include <CrySystem/XML/IXml.h>

class CLensFlareItemTree final : public CLensFlareTreeWidget
{
public:
	explicit CLensFlareItemTree(QWidget* pParent = nullptr);

	void UpdateLensFlareItem(QTreeWidgetItem* pSelectedItem, const QPoint& screenPos);
	void UpdateDraggingFromOtherWindow();
	bool SelectItemByCursorPos(bool* pOutChanged = nullptr);
	void Drop(XmlNodeRef xmlNode, const QPoint& screenPos);

protected:
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;
	void keyPressEvent(QKeyEvent* pEvent) override;
	void startDrag(Qt::DropActions supportedActions) override;

private:
	void AssignLensFlareToLightEntity(XmlNodeRef xmlNode, const QPoint& screenPos) const;
};
