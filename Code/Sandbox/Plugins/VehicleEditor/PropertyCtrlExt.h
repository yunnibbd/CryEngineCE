// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QT/Widgets/QVarBlockPropertyTree.h>

#include <functional>

class CPropertyCtrlExt : public QVarBlockPropertyTree
{
public:
	explicit CPropertyCtrlExt(QWidget* pParent = nullptr);

	void SetVehicleVar(IVariable* pVariable) { m_pVehicleVar = pVariable; }
	void SetVarBlock(CVarBlock* pVarBlock);
	void Reload();
	void SetUpdateCallback(std::function<void(IVariable*)> callback);

private:
	void OnContextMenu(const QPoint& point);
	void OnAddChild(IVariable* pVariable);
	void OnDeleteChild(IVariable* pVariable);
	void OnGetEffect(IVariable* pVariable);
	void OnItemChange(IVariable* pVariable);

	CVarBlockPtr                    m_pCurrentVarBlock;
	IVariable*                      m_pVehicleVar;
	std::function<void(IVariable*)> m_updateCallback;
};
