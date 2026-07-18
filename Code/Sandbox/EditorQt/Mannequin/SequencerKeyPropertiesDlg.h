// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Controls/PropertyCtrl.h"
#include "SequencerDopeSheetBase.h"
#include "SequencerSequence.h"
#include "SequencerUtils.h"

#include <QWidget>

class CSequencerKeyPropertiesDlg;
class QDoubleSpinBox;
class QSpinBox;
class QTreeWidget;

class CSequencerKeyUIControls : public _i_reference_target_t
{
public:
	using SelectedKey = CSequencerUtils::SelectedKey;
	using SelectedKeys = CSequencerUtils::SelectedKeys;

	CSequencerKeyUIControls() { m_pVarBlock = new CVarBlock; }
	void SetKeyPropertiesDlg(CSequencerKeyPropertiesDlg* pDlg) { m_pKeyPropertiesDlg = pDlg; }
	CVarBlock* GetVarBlock() const { return m_pVarBlock; }

	virtual bool SupportTrackType(ESequencerParamType type) const = 0;
	void CreateVars() { m_pVarBlock->DeleteAllVariables(); OnCreateVars(); }
	virtual bool OnKeySelectionChange(SelectedKeys& keys) = 0;
	virtual void OnUIChange(IVariable* pVar, SelectedKeys& keys) = 0;
	void OnInternalVariableChange(IVariable* pVar);

protected:
	virtual void OnCreateVars() = 0;

	template<class T, class U>
	static void SyncValue(CSmartVariable<T>& var, U& value, bool copyToUI, IVariable* pSrcVar = nullptr)
	{
		if (copyToUI)
			var = value;
		else if (!pSrcVar || pSrcVar == var.GetVar())
			value = var;
	}

	void AddVariable(CVariableBase& varArray, IVariable& var, const char* varName, unsigned char dataType = IVariable::DT_SIMPLE)
	{
		if (varName)
			var.SetName(varName);
		var.SetDataType(dataType);
		var.AddOnSetCallback(functor(*this, &CSequencerKeyUIControls::OnInternalVariableChange));
		varArray.AddVariable(&var);
	}

	void AddVariable(CVariableBase& var, const char* varName, unsigned char dataType = IVariable::DT_SIMPLE)
	{
		if (varName)
			var.SetName(varName);
		var.SetDataType(dataType);
		var.AddOnSetCallback(functor(*this, &CSequencerKeyUIControls::OnInternalVariableChange));
		m_pVarBlock->AddVariable(&var);
	}

	void RefreshSequencerKeys();

	_smart_ptr<CVarBlock>       m_pVarBlock;
	CSequencerKeyPropertiesDlg* m_pKeyPropertiesDlg = nullptr;
};

//! Compact Qt header shown above the selected key properties.
class CSequencerTrackPropsDlg final : public QWidget
{
public:
	explicit CSequencerTrackPropsDlg(QWidget* pParent = nullptr);

	void SetSequence(CSequencerSequence* pSequence);
	bool OnKeySelectionChange(CSequencerUtils::SelectedKeys& keys);

private:
	void SetCurrKey(int key);
	void OnKeyNumberChanged(int keyNumber);
	void OnTimeChanged(double time);

	_smart_ptr<CSequencerTrack> m_track;
	int                         m_key = -1;
	QSpinBox*                   m_pKeyNumber = nullptr;
	QDoubleSpinBox*             m_pTime = nullptr;
};

class CSequencerKeyPropertiesDlg : public QWidget, public ISequencerEventsListener
{
public:
	explicit CSequencerKeyPropertiesDlg(bool overrideConstruct = false, QWidget* pParent = nullptr);
	~CSequencerKeyPropertiesDlg() override;

	void SetKeysCtrl(CSequencerDopeSheetBase* pKeysCtrl)
	{
		m_keysCtrl = pKeysCtrl;
		if (m_keysCtrl)
			m_keysCtrl->SetKeyPropertiesDlg(this);
	}

	void SetSequence(CSequencerSequence* pSequence);
	CSequencerSequence* GetSequence() { return m_pSequence; }

	void PopulateVariables();
	void PopulateVariables(CPropertyCtrl& propCtrl);
	void OnKeySelectionChange() override;
	void CreateAllVars();
	void SetVarValue(const char* varName, const char* varValue);

protected:
	void AddVars(CSequencerKeyUIControls* pUI);
	void ReloadValues();
	void RedrawProperties();
	void ClearPropertySelection();
	void SetPropertiesEnabled(bool enabled);
	void SetPropertiesReadOnly(bool readOnly);
	void SetDisplayOnlyModified(bool displayOnlyModified);

	std::vector<_smart_ptr<CSequencerKeyUIControls>> m_keyControls;
	_smart_ptr<CVarBlock>                            m_pVarBlock;
	_smart_ptr<CSequencerSequence>                   m_pSequence;
	CSequencerTrackPropsDlg                          m_wndTrackProps;
	CSequencerDopeSheetBase*                         m_keysCtrl = nullptr;
	CSequencerTrack*                                 m_pLastTrackSelected = nullptr;

private:
	void OnVarChange(IVariable* pVar);
	void RebuildPropertyTree();
	void AddVariableToTree(IVariable* pVariable, class QTreeWidgetItem* pParent);
	void OnTreeItemChanged(class QTreeWidgetItem* pItem, int column);

	QTreeWidget* m_pPropertyTree = nullptr;
	bool         m_updatingTree = false;
	bool         m_readOnly = false;
	bool         m_displayOnlyModified = false;
};
