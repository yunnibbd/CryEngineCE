// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SmartObjectListDialog.h"

#include <CryString/CryString.h>

class CSmartObjectActionDialog : public CSmartObjectListDialog
{
public:
	explicit CSmartObjectActionDialog(QWidget* pParent = nullptr);

	void SetSOAction(const string& action)
	{
		m_soAction = action;
		SelectItem(QString::fromLocal8Bit(m_soAction.c_str()));
	}
	const string& GetSOAction() const               { return m_soAction; }

private:
	void OnSelectionChanged() override;
	void OnNewBtn() override;
	void OnEditBtn() override;
	void OnRefreshBtn() override;
	void GetSmartObjectActions(std::vector<string>& values) const;

	string m_soAction;
};
