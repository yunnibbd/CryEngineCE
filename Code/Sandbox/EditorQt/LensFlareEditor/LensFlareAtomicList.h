// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QListWidget>

struct FlareInfo;

class CLensFlareAtomicList final : public QListWidget
{
public:
	explicit CLensFlareAtomicList(QWidget* pParent = nullptr);

	void FillAtomicItems();

protected:
	void mousePressEvent(QMouseEvent* pEvent) override;
	void mouseMoveEvent(QMouseEvent* pEvent) override;
	void mouseReleaseEvent(QMouseEvent* pEvent) override;

private:
	bool InsertItem(const FlareInfo& flareInfo);
	void OnDropItem(const QPoint& point);
	void OnDraggingItem(const QPoint& point);

	QPoint m_dragStartPosition;
	bool   m_dragging = false;
};
