// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QTreeWidget>

class CHyperGraphDialog;

class CHyperGraphComponentsReportCtrl : public QTreeWidget
{
public:
	explicit CHyperGraphComponentsReportCtrl(QWidget* pParent = nullptr);

	void SetDialog(CHyperGraphDialog* pDialog) { m_pDialog = pDialog; }
	void Reload();
	void SetComponentFilterMask(uint32 mask) { m_mask = mask; }
	void SetSearchKeyword(const QString& keyword);

protected:
	void startDrag(Qt::DropActions supportedActions) override;
	void drawBranches(QPainter* pPainter, const QRect& rect, const QModelIndex& index) const override;

private:
	CHyperGraphDialog*   m_pDialog = nullptr;
	uint32               m_mask = 0;
	std::vector<string>  m_searchKeywords;
};
