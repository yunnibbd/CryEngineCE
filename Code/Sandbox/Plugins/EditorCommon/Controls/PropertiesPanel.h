// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"
#include "Util/Variable.h"

#include <QWidget>

#include <list>

class QLabel;
class QVarBlockPropertyTree;

//! Qt property panel for the legacy CVarBlock data model.
class EDITOR_COMMON_API CPropertiesPanel : public QWidget
{
public:
	explicit CPropertiesPanel(QWidget* pParent = nullptr);

	typedef Functor1<IVariable*> UpdateCallback;

	void ReloadValues();
	void DeleteVars();
	void AddVars(CVarBlock* pVarBlock, const UpdateCallback& callback = nullptr);
	void SetVarBlock(CVarBlock* pVarBlock, const UpdateCallback& callback = nullptr, bool resizeToFit = true);

	void SetMultiSelect(bool enable);
	bool IsMultiSelect() const { return m_multiSelect; }

	void SetTitle(const char* title);
	virtual void ResizeToFitProperties();

	template<class T>
	void SyncValue(CSmartVariable<T>& var, T& value, bool copyToUi, IVariable* pSourceVariable = nullptr)
	{
		if (copyToUi)
			var = value;
		else if (!pSourceVariable || pSourceVariable == var.GetVar())
			value = var;
	}

	void SyncValueFlag(CSmartVariable<bool>& var, int& flags, int flag, bool copyToUi, IVariable* pVariable = nullptr)
	{
		if (copyToUi)
			var = (flags & flag) != 0;
		else if (!pVariable || var.GetVar() == pVariable)
			flags = var ? (flags | flag) : (flags & ~flag);
	}

	void AddVariable(CVariableBase& varArray, CVariableBase& var, const char* name, unsigned char dataType = IVariable::DT_SIMPLE)
	{
		if (name)
			var.SetName(name);
		var.SetDataType(dataType);
		varArray.AddVariable(&var);
	}

	void AddVariable(CVarBlock* pVars, CVariableBase& var, const char* name, unsigned char dataType = IVariable::DT_SIMPLE)
	{
		if (name)
			var.SetName(name);
		var.SetDataType(dataType);
		pVars->AddVariable(&var);
	}

	void UpdateVarBlock(CVarBlock* pVars);
	QVarBlockPropertyTree* GetPropertyCtrl() { return m_pPropertyTree; }

private:
	void OnPropertyChanged(IVariable* pVariable);

	QLabel*                   m_pTitleLabel;
	QVarBlockPropertyTree*    m_pPropertyTree;
	bool                      m_multiSelect = false;
	_smart_ptr<CVarBlock>     m_varBlock;
	std::list<UpdateCallback> m_updateCallbacks;
};
