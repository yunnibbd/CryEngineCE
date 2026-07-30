// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "SmartObjectHelperDialog.h"

#include "ItemDescriptionDlg.h"
#include "SmartObjectLibrary.h"

CSmartObjectHelperDialog::CSmartObjectHelperDialog(QWidget* pParent, bool allowEmpty, bool fromTemplate, bool showAuto)
	: CSmartObjectListDialog(QStringLiteral("SmartObjectHelpers"), tr("Smart Object Helpers"), tr("&Choose Smart Object Helper:"), pParent)
	, m_allowEmpty(allowEmpty)
	, m_fromTemplate(fromTemplate)
	, m_showAuto(showAuto)
{
	SetButtonsEnabled(false, true, false, false);
	OnRefreshBtn();
}

void CSmartObjectHelperDialog::OnDeleteBtn()
{
}

void CSmartObjectHelperDialog::OnNewBtn()
{
}

void CSmartObjectHelperDialog::OnEditBtn()
{
	if (m_soHelper.empty())
		return;

	auto itHelper = CSOLibrary::FindHelper(m_className.c_str(), m_soHelper.c_str());
	if (itHelper == CSOLibrary::GetHelpers().end())
		return;

	CItemDescriptionDlg dlg(this, false);
	dlg.m_sCaption = "Edit Helper";
	dlg.m_sItemCaption = "Helper &name:";
	dlg.m_sItemEdit = itHelper->name;
	dlg.m_sDescription = itHelper->description;
	if (dlg.DoModal() == QDialog::Accepted && CSOLibrary::StartEditing())
	{
		itHelper->description = dlg.m_sDescription.c_str();
		SetDescription(QString::fromLocal8Bit(dlg.m_sDescription.c_str()));
	}
}

void CSmartObjectHelperDialog::OnRefreshBtn()
{
	const string selectedHelper = m_soHelper;
	ClearItems();
	if (m_allowEmpty)
		AddItem(QString());
	if (m_showAuto)
	{
		AddItem(QStringLiteral("<Auto>"));
		AddItem(QStringLiteral("<AutoInverse>"));
	}

	const auto helpersEnd = CSOLibrary::HelpersUpperBound(m_className.c_str());
	for (auto it = CSOLibrary::HelpersLowerBound(m_className.c_str()); it != helpersEnd; ++it)
		AddItem(QString::fromLocal8Bit(it->name.c_str()));

	if (m_fromTemplate)
	{
		auto itClass = CSOLibrary::FindClass(m_className.c_str());
		if (itClass != CSOLibrary::GetClasses().end() && itClass->pClassTemplateData)
		{
			for (const CSOLibrary::CClassTemplateData::CTemplateHelper& helper : itClass->pClassTemplateData->helpers)
				AddItem(QString::fromLocal8Bit(helper.name.c_str()));
		}
	}

	SelectItem(QString::fromLocal8Bit(selectedHelper.c_str()));
	SetEditEnabled(CSOLibrary::FindHelper(m_className.c_str(), m_soHelper.c_str()) != CSOLibrary::GetHelpers().end());
	UpdateDescription();
}

void CSmartObjectHelperDialog::OnSelectionChanged()
{
	MarkSelectionChanged();
	SetOkEnabled(HasSelection());
	if (HasSelection())
		m_soHelper = SelectedText().toLocal8Bit().constData();
	else
		m_soHelper.clear();

	SetEditEnabled(CSOLibrary::FindHelper(m_className.c_str(), m_soHelper.c_str()) != CSOLibrary::GetHelpers().end());
	UpdateDescription();
}

void CSmartObjectHelperDialog::UpdateDescription()
{
	QString description;
	if (m_soHelper == "<Auto>")
	{
		description = tr("The helper gets extracted automatically from the chosen animation.");
	}
	else if (m_soHelper == "<AutoInverse>")
	{
		description = tr("The helper gets extracted automatically from the chosen animation, then rotated by 180 degrees.");
	}
	else if (!m_soHelper.empty())
	{
		auto itHelper = CSOLibrary::FindHelper(m_className.c_str(), m_soHelper.c_str());
		if (itHelper != CSOLibrary::GetHelpers().end())
			description = QString::fromLocal8Bit(itHelper->description.c_str());
	}
	SetDescription(description);
}
