// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "SmartObjectListDialog.h"

#include <CryString/CryString.h>

class CSmartObjectTemplateDialog : public CSmartObjectListDialog
{
public:
	explicit CSmartObjectTemplateDialog(QWidget* pParent = nullptr);

	void        SetSOTemplate(const char* szTemplate);
	const char* GetSOTemplate() const;
	int         GetSOTemplateId() const { return m_templateId; }

private:
	void OnSelectionChanged() override;
	void OnNewBtn() override;
	void OnEditBtn() override;
	void OnDeleteBtn() override;
	void OnRefreshBtn() override;
	void UpdateDescription();

	int    m_templateId;
	string m_templateName;
};
