// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <ICryMannequin.h>
#include <QWidget>

class QVarBlockPropertyTree;

class CTagSelectionControl : public QWidget
{
public:
	explicit CTagSelectionControl(QWidget* pParent = nullptr);
	~CTagSelectionControl() override = default;

	void                  SetTagDef(const CTagDefinition* pTagDef);
	const CTagDefinition* GetTagDef() const;

	CVarBlockPtr GetVarBlock() const;

	TagState GetTagState() const;
	void     SetTagState(TagState tagState);

	typedef Functor1<CTagSelectionControl*> OnTagStateChangeCallback;
	void SetOnTagStateChangeCallback(OnTagStateChangeCallback onTagStateChangeCallback);

private:
	void Reset();
	void OnInternalVariableChange(IVariable* pVar);
	void OnTagStateChange();

	const CTagDefinition*             m_pTagDef;
	CVarBlockPtr                      m_pVarBlock;
	std::vector<CSmartVariable<bool>> m_tagVarList;
	std::vector<CSmartVariableEnum<int>> m_tagGroupList;
	QVarBlockPropertyTree*            m_pPropertyTree;
	bool                              m_ignoreInternalVariableChange;
	OnTagStateChangeCallback          m_onTagStateChangeCallback;
};
