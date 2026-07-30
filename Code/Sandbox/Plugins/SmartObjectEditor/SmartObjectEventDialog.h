// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SmartObjectListDialog.h"

#include <CryString/CryString.h>

class CSmartObjectEventDialog : public CSmartObjectListDialog
{
public:
	explicit CSmartObjectEventDialog(QWidget* pParent = nullptr);

	void SetSOEvent(const string& eventName)
	{
		m_soEvent = eventName;
		SelectItem(QString::fromLocal8Bit(m_soEvent.c_str()));
	}
	const string& GetSOEvent() const                  { return m_soEvent; }

private:
	void OnSelectionChanged() override;
	void OnNewBtn() override;
	void OnEditBtn() override;
	void OnDeleteBtn() override;
	void OnRefreshBtn() override;
	void UpdateDescription();

	string m_soEvent;
};
