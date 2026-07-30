// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "SmartObjectEventDialog.h"

#include "Controls/QuestionDialog.h"
#include "ItemDescriptionDlg.h"
#include "SmartObjectLibrary.h"

CSmartObjectEventDialog::CSmartObjectEventDialog(QWidget* pParent)
	: CSmartObjectListDialog(QStringLiteral("SmartObjectEvents"), tr("Smart Object Events"), tr("&Choose Smart Object Event:"), pParent)
{
	SetButtonsEnabled(true, true, false, false);
	OnRefreshBtn();
}

void CSmartObjectEventDialog::OnDeleteBtn()
{
}

void CSmartObjectEventDialog::OnNewBtn()
{
	CItemDescriptionDlg dlg(this);
	dlg.m_sCaption = "New Event";
	dlg.m_sItemCaption = "Event &name:";
	dlg.m_sDescription = "";
	if (dlg.DoModal() != QDialog::Accepted)
		return;

	const QString eventText = QString::fromLocal8Bit(dlg.m_sItemEdit.c_str());
	if (ContainsItem(eventText))
	{
		m_soEvent = dlg.m_sItemEdit;
		SelectItem(eventText);
		CQuestionDialog::SWarning(QObject::tr(""), QObject::tr("Entered event name already exists and might be used for something else...\n\nThe event will be not created!"));
	}
	else if (CSOLibrary::StartEditing())
	{
		m_soEvent = dlg.m_sItemEdit;
		AddItem(eventText);
		SelectItem(eventText);
		SetDescription(QString::fromLocal8Bit(dlg.m_sDescription.c_str()));
		CSOLibrary::AddEvent(m_soEvent.c_str(), dlg.m_sDescription.c_str());
	}

	MarkSelectionChanged();
	SetOkEnabled(true);
}

void CSmartObjectEventDialog::OnEditBtn()
{
	if (m_soEvent.empty())
		return;

	auto it = CSOLibrary::FindEvent(m_soEvent.c_str());
	if (it == CSOLibrary::GetEvents().end())
		return;

	CItemDescriptionDlg dlg(this, false);
	dlg.m_sCaption = "Edit Event";
	dlg.m_sItemCaption = "Event &name:";
	dlg.m_sItemEdit = m_soEvent.c_str();
	dlg.m_sDescription = it->description;
	if (dlg.DoModal() == QDialog::Accepted && CSOLibrary::StartEditing())
	{
		it->description = dlg.m_sDescription.c_str();
		SetDescription(QString::fromLocal8Bit(dlg.m_sDescription.c_str()));
	}
}

void CSmartObjectEventDialog::OnRefreshBtn()
{
	const string selectedEvent = m_soEvent;
	ClearItems();
	AddItem(QString());
	for (const CSOLibrary::CEventData& eventData : CSOLibrary::GetEvents())
		AddItem(QString::fromLocal8Bit(eventData.name.c_str()));

	SelectItem(QString::fromLocal8Bit(selectedEvent.c_str()));
	UpdateDescription();
}

void CSmartObjectEventDialog::OnSelectionChanged()
{
	MarkSelectionChanged();
	SetOkEnabled(HasSelection());
	if (HasSelection())
		m_soEvent = SelectedText().toLocal8Bit().constData();
	else
		m_soEvent.clear();
	UpdateDescription();
}

void CSmartObjectEventDialog::UpdateDescription()
{
	QString description;
	if (!m_soEvent.empty())
	{
		auto it = CSOLibrary::FindEvent(m_soEvent.c_str());
		if (it != CSOLibrary::GetEvents().end())
			description = QString::fromLocal8Bit(it->description.c_str());
	}
	SetDescription(description);
}
