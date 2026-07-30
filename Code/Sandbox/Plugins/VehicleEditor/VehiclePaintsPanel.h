// Copyright 2010-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "IDataBaseManager.h"

#include <QWidget>

class QListWidget;
class QPushButton;
class QVarBlockPropertyTree;
struct IVariable;

class CVehiclePaintsPanel final
	: public QWidget
	, public IDataBaseManagerListener
{
public:
	explicit CVehiclePaintsPanel(QWidget* pParent = nullptr);
	~CVehiclePaintsPanel() override;

	void InitPaints(IVariable* pPaints);
	void Clear();

	void OnDataBaseItemEvent(IDataBaseItem* pItem, EDataBaseItemEvent event) override;

private:
	void CreateNewPaint(const string& paintName);
	void RebuildPaintNames();
	void OnAddNewPaint();
	void OnRemoveSelectedPaint();
	void OnAssignMaterialToSelectedPaint();
	void OnPaintNameSelectionChanged();

	bool   IsPaintNameSelected() const;
	string GetSelectedPaintName() const;
	int    GetSelectedPaintNameVarIndex() const;
	void   RenameSelectedPaintName(const string& name);
	void   AddPaintName(const string& paintName, int paintVarIndex);
	void   ClearPaintNames();

	void HidePaintProperties();
	void ShowPaintPropertiesByName(const string& paintName);
	void ShowPaintPropertiesByVarIndex(int paintVarIndex);
	void ShowPaintProperties(IVariable* pPaint);

	IVariable* GetPaintVarByName(const string& paintName);
	IVariable* GetPaintVarByIndex(int index);

	void OnSelectedPaintNameChanged(IVariable* pVariable);
	void UpdateAssignMaterialButtonState();

	QListWidget*           m_pPaintNames;
	QVarBlockPropertyTree* m_pPaintProperties;
	QPushButton*           m_pAssignMaterialButton;
	IVariable*             m_pPaints = nullptr;
	IVariable*             m_pSelectedPaint = nullptr;
};
