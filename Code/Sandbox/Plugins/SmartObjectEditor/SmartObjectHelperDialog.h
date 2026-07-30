// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SmartObjectListDialog.h"

#include <CryString/CryString.h>

class CSmartObjectHelperDialog : public CSmartObjectListDialog
{
public:
	CSmartObjectHelperDialog(QWidget* pParent = nullptr, bool allowEmpty = true, bool fromTemplate = false, bool showAuto = false);

	void SetSOHelper(const string& className, const string& helper)
	{
		m_className = className;
		m_soHelper = helper;
		OnRefreshBtn();
	}
	const string& GetSOHelper() const { return m_soHelper; }

private:
	void OnSelectionChanged() override;
	void OnNewBtn() override;
	void OnEditBtn() override;
	void OnDeleteBtn() override;
	void OnRefreshBtn() override;
	void UpdateDescription();

	string m_className;
	string m_soHelper;
	bool   m_allowEmpty;
	bool   m_fromTemplate;
	bool   m_showAuto;
};
