// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "SmartObjectTemplateDialog.h"
#include "SmartObjectEditorBridge.h"

CSmartObjectTemplateDialog::CSmartObjectTemplateDialog(QWidget* pParent)
	: CSmartObjectListDialog(QStringLiteral("SmartObjectTemplates"), tr("Smart Object Templates"), tr("&Choose Smart Object Template:"), pParent)
	, m_templateId(-1)
{
	SetButtonsEnabled(false, false, false, false);
	OnRefreshBtn();
}

void CSmartObjectTemplateDialog::OnDeleteBtn()
{
}

void CSmartObjectTemplateDialog::OnNewBtn()
{
}

void CSmartObjectTemplateDialog::OnEditBtn()
{
}

void CSmartObjectTemplateDialog::OnRefreshBtn()
{
	ClearItems();

	const std::vector<SSmartObjectTemplateInfo> templates = GetSmartObjectTemplates();
	for (const SSmartObjectTemplateInfo& entry : templates)
		AddItem(QString::fromLocal8Bit(entry.name.c_str()), entry.id);

	if (m_templateId >= 0)
	{
		for (const SSmartObjectTemplateInfo& entry : templates)
		{
			if (entry.id == m_templateId)
			{
				m_templateName = entry.name;
				SelectItem(QString::fromLocal8Bit(entry.name.c_str()));
				break;
			}
		}
	}

	SetOkEnabled(m_templateId >= 0 && HasSelection());
	UpdateDescription();
}

void CSmartObjectTemplateDialog::OnSelectionChanged()
{
	MarkSelectionChanged();
	bool validId = false;
	m_templateId = SelectedData().toInt(&validId);
	if (!validId)
	{
		m_templateId = -1;
		m_templateName.clear();
	}
	else
	{
		m_templateName = SelectedText().toLocal8Bit().constData();
	}
	SetOkEnabled(m_templateId >= 0);
	UpdateDescription();
}

void CSmartObjectTemplateDialog::UpdateDescription()
{
	QString description;
	if (m_templateId >= 0)
	{
		for (const SSmartObjectTemplateInfo& entry : GetSmartObjectTemplates())
		{
			if (entry.id == m_templateId)
			{
				description = QString::fromLocal8Bit(entry.description.c_str());
				break;
			}
		}
	}
	SetDescription(description);
}

void CSmartObjectTemplateDialog::SetSOTemplate(const char* szTemplate)
{
	m_templateId = -1;
	m_templateName.clear();
	for (const SSmartObjectTemplateInfo& entry : GetSmartObjectTemplates())
	{
		if (entry.name == (szTemplate ? szTemplate : ""))
		{
			m_templateId = entry.id;
			m_templateName = entry.name;
			SelectItem(QString::fromLocal8Bit(entry.name.c_str()));
			break;
		}
	}

	SetOkEnabled(m_templateId >= 0 && HasSelection());
	UpdateDescription();
}

const char* CSmartObjectTemplateDialog::GetSOTemplate() const
{
	return m_templateId >= 0 ? m_templateName.c_str() : "";
}
