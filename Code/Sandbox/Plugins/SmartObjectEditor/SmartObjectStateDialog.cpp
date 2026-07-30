// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "ItemDescriptionDlg.h"
#include "SmartObjectLibrary.h"
#include "SmartObjectStateDialog.h"
#include "Controls/QuestionDialog.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegExp>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
QString StateToQString(const char* value)
{
	return QString::fromLocal8Bit(value ? value : "");
}

string StateToString(const QString& value)
{
	return string(value.toLocal8Bit().constData());
}
}

CSmartObjectStateDialog::CSmartObjectStateDialog(QWidget* pParent, bool multi, bool hasAdvanced)
	: CEditorDialog(QStringLiteral("SmartObjectState"), pParent)
	, m_bMultiple(multi)
	, m_bHasAdvanced(hasAdvanced)
	, m_pTree(new QTreeWidget(this))
	, m_pDescription(new QLabel(this))
	, m_pIncludeList(new QLabel(this))
	, m_pExcludeList(new QLabel(this))
	, m_pEditButton(new QPushButton(tr("&Edit..."), this))
	, m_pOkButton(nullptr)
	, m_pCancelButton(nullptr)
{
	setWindowTitle(m_bMultiple ? tr("Include/Exclude Smart Object States") : tr("Smart Object State"));
	m_pTree->setColumnCount(m_bMultiple ? 2 : 1);
	m_pTree->setHeaderLabels(m_bMultiple ? QStringList{ tr("State"), tr("Selection") } : QStringList{ tr("State") });
	m_pTree->setSortingEnabled(true);
	m_pDescription->setWordWrap(true);
	m_pDescription->setFrameShape(QFrame::StyledPanel);
	m_pDescription->setMinimumHeight(64);
	for (QLabel* pLabel : { m_pIncludeList, m_pExcludeList })
	{
		pLabel->setWordWrap(true);
		pLabel->setFrameShape(QFrame::StyledPanel);
		pLabel->setMinimumHeight(34);
		pLabel->setVisible(m_bMultiple);
	}

	auto* pNewButton = new QPushButton(tr("&New..."), this);
	auto* pRefreshButton = new QPushButton(tr("Re&fresh"), this);
	auto* pAdvancedButton = new QPushButton(tr("Advanced..."), this);
	pAdvancedButton->setVisible(m_bMultiple && m_bHasAdvanced);
	auto* pCommands = new QVBoxLayout;
	pCommands->addWidget(pNewButton);
	pCommands->addWidget(m_pEditButton);
	pCommands->addWidget(pRefreshButton);
	pCommands->addStretch(1);

	auto* pTreeLayout = new QHBoxLayout;
	pTreeLayout->addWidget(m_pTree, 1);
	pTreeLayout->addLayout(pCommands);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pOkButton = pButtons->button(QDialogButtonBox::Ok);
	m_pCancelButton = pButtons->button(QDialogButtonBox::Cancel);
	m_pOkButton->setEnabled(false);
	m_pCancelButton->setText(tr("Close"));

	auto* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(new QLabel(m_bMultiple ? tr("Choose Smart Object States (double-click to cycle):") : tr("Choose Smart Object State:"), this));
	pLayout->addLayout(pTreeLayout, 1);
	pLayout->addWidget(new QLabel(tr("Description:"), this));
	pLayout->addWidget(m_pDescription);
	if (m_bMultiple)
	{
		pLayout->addWidget(new QLabel(tr("Include:"), this));
		pLayout->addWidget(m_pIncludeList);
		pLayout->addWidget(new QLabel(tr("Exclude:"), this));
		pLayout->addWidget(m_pExcludeList);
	}
	auto* pBottomLayout = new QHBoxLayout;
	pBottomLayout->addWidget(pAdvancedButton);
	pBottomLayout->addStretch(1);
	pBottomLayout->addWidget(pButtons);
	pLayout->addLayout(pBottomLayout);

	connect(m_pTree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem*, QTreeWidgetItem*) { UpdateSelection(); });
	connect(m_pTree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* pItem, int)
	{
		if (!IsStateItem(pItem))
			return;
		if (m_bMultiple)
			CycleState(pItem);
		else
			done(QDialog::Accepted);
	});
	connect(m_pTree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* pItem, int column)
	{
		if (m_bMultiple && column == 1 && IsStateItem(pItem))
			CycleState(pItem);
	});
	connect(pNewButton, &QPushButton::clicked, this, &CSmartObjectStateDialog::OnNewBtn);
	connect(m_pEditButton, &QPushButton::clicked, this, &CSmartObjectStateDialog::OnEditBtn);
	connect(pRefreshButton, &QPushButton::clicked, this, &CSmartObjectStateDialog::Refresh);
	connect(pAdvancedButton, &QPushButton::clicked, this, [this]() { StoreResult(); done(IDCONTINUE); });
	connect(pButtons, &QDialogButtonBox::accepted, this, [this]() { StoreResult(); done(QDialog::Accepted); });
	connect(pButtons, &QDialogButtonBox::rejected, this, [this]() { done(QDialog::Rejected); });

	resize(560, m_bMultiple ? 700 : 540);
}

int CSmartObjectStateDialog::DoModal()
{
	Refresh();
	return exec();
}

bool CSmartObjectStateDialog::IsStateItem(const QTreeWidgetItem* pItem) const
{
	return pItem && pItem->data(0, Qt::UserRole).toBool();
}

QTreeWidgetItem* CSmartObjectStateDialog::AddItem(const char* name, const char* location, QHash<QString, QTreeWidgetItem*>& folders)
{
	QTreeWidgetItem* pParent = nullptr;
	QString path;
	for (const QString& part : StateToQString(location).split(QLatin1Char('/'), QString::SkipEmptyParts))
	{
		path += part.toLower() + QLatin1Char('/');
		QTreeWidgetItem* pFolder = folders.value(path, nullptr);
		if (!pFolder)
		{
			pFolder = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTree);
			pFolder->setText(0, part);
			folders.insert(path, pFolder);
		}
		pParent = pFolder;
	}
	auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTree);
	pItem->setText(0, StateToQString(name));
	pItem->setData(0, Qt::UserRole, true);
	pItem->setData(0, Qt::UserRole + 1, static_cast<int>(EStateMode::None));
	m_itemsByName.insert(StateToQString(name).toLower(), pItem);
	return pItem;
}

QTreeWidgetItem* CSmartObjectStateDialog::FindItem(const char* name) const
{
	return m_itemsByName.value(StateToQString(name).toLower(), nullptr);
}

void CSmartObjectStateDialog::SetItemMode(QTreeWidgetItem* pItem, EStateMode mode)
{
	if (!IsStateItem(pItem))
		return;
	pItem->setData(0, Qt::UserRole + 1, static_cast<int>(mode));
	pItem->setText(1, mode == EStateMode::Include ? tr("Include") : mode == EStateMode::Exclude ? tr("Exclude") : QString());
	pItem->setForeground(1, mode == EStateMode::Include ? QColor(80, 190, 100) : mode == EStateMode::Exclude ? QColor(220, 100, 100) : palette().text().color());
	QFont font = pItem->font(0);
	font.setBold(mode != EStateMode::None);
	pItem->setFont(0, font);
}

void CSmartObjectStateDialog::CycleState(QTreeWidgetItem* pItem)
{
	const int current = pItem->data(0, Qt::UserRole + 1).toInt();
	const EStateMode next = static_cast<EStateMode>((current + 1) % 3);
	const string name = StateToString(pItem->text(0));
	m_positive.erase(name);
	m_negative.erase(name);
	if (next == EStateMode::Include)
		m_positive.insert(name);
	else if (next == EStateMode::Exclude)
		m_negative.insert(name);
	SetItemMode(pItem, next);
	UpdateCurrentStates(true);
}

void CSmartObjectStateDialog::Refresh()
{
	m_positive.clear();
	m_negative.clear();
	if (m_bMultiple)
	{
		const size_t separator = m_sSOState.find('-');
		const string positiveText = !m_sSOState.empty() && m_sSOState[0] != '-'
			? m_sSOState.substr(0, separator)
			: string();
		const string negativeText = separator != string::npos
			? m_sSOState.substr(separator + 1)
			: string();
		for (const auto& pair : { std::make_pair(positiveText, &m_positive), std::make_pair(negativeText, &m_negative) })
		{
			const QStringList tokens = StateToQString(pair.first.c_str()).split(
				QRegExp(QStringLiteral("[ !\\\"#$%&'()*+,\\-./:;<=>?@\\[\\]\\\\^`{|}~]+")), QString::SkipEmptyParts);
			for (const QString& tokenText : tokens)
			{
				const string token = StateToString(tokenText);
				if (!CItemDescriptionDlg::ValidateItem(token.c_str()))
					continue;
				if (CSOLibrary::FindState(token.c_str()) == CSOLibrary::GetStates().end())
					CSOLibrary::AddState(token.c_str(), "", "");
				pair.second->insert(token);
			}
		}
	}

	QSignalBlocker blocker(m_pTree);
	m_pTree->clear();
	m_itemsByName.clear();
	QHash<QString, QTreeWidgetItem*> folders;
	for (auto it = CSOLibrary::GetStates().begin(); it != CSOLibrary::GetStates().end(); ++it)
		AddItem(it->name.c_str(), it->location.c_str(), folders);

	QTreeWidgetItem* pSelected = nullptr;
	if (m_bMultiple)
	{
		for (const string& name : m_positive)
			if (QTreeWidgetItem* pItem = FindItem(name.c_str())) { SetItemMode(pItem, EStateMode::Include); pSelected = pItem; }
		for (const string& name : m_negative)
			if (QTreeWidgetItem* pItem = FindItem(name.c_str())) { SetItemMode(pItem, EStateMode::Exclude); pSelected = pItem; }
		UpdateCurrentStates(false);
	}
	else
	{
		pSelected = FindItem(m_sSOState.c_str());
		if (pSelected)
		{
			QFont font = pSelected->font(0);
			font.setBold(true);
			pSelected->setFont(0, font);
		}
	}
	m_pTree->sortItems(0, Qt::AscendingOrder);
	m_pTree->expandToDepth(0);
	if (pSelected)
	{
		m_pTree->setCurrentItem(pSelected);
		m_pTree->scrollToItem(pSelected);
	}
	m_pEditButton->setEnabled(IsStateItem(pSelected));
	m_pOkButton->setEnabled(false);
	m_pCancelButton->setText(tr("Close"));
	if (IsStateItem(pSelected))
	{
		auto it = CSOLibrary::FindState(StateToString(pSelected->text(0)).c_str());
		m_pDescription->setText(it != CSOLibrary::GetStates().end() ? StateToQString(it->description.c_str()) : QString());
	}
	else
		m_pDescription->clear();
}

void CSmartObjectStateDialog::UpdateSelection()
{
	QTreeWidgetItem* pItem = m_pTree->currentItem();
	const bool isState = IsStateItem(pItem);
	m_pEditButton->setEnabled(isState);
	if (!isState)
	{
		m_pDescription->clear();
		return;
	}
	const string name = StateToString(pItem->text(0));
	auto it = CSOLibrary::FindState(name.c_str());
	m_pDescription->setText(it != CSOLibrary::GetStates().end() ? StateToQString(it->description.c_str()) : QString());
	if (!m_bMultiple)
	{
		if (QTreeWidgetItem* pOld = FindItem(m_sSOState.c_str()))
		{
			QFont font = pOld->font(0);
			font.setBold(false);
			pOld->setFont(0, font);
		}
		m_sSOState = name;
		QFont font = pItem->font(0);
		font.setBold(true);
		pItem->setFont(0, font);
		setWindowTitle(tr("Smart Object State: %1").arg(pItem->text(0)));
		m_pOkButton->setEnabled(true);
		m_pCancelButton->setText(tr("Cancel"));
	}
}

void CSmartObjectStateDialog::UpdateCurrentStates(bool markModified)
{
	string includeText;
	for (const string& name : m_positive) { if (!includeText.empty()) includeText += ','; includeText += name; }
	string excludeText;
	for (const string& name : m_negative) { if (!excludeText.empty()) excludeText += ','; excludeText += name; }
	m_pIncludeList->setText(StateToQString(includeText.c_str()));
	m_pExcludeList->setText(StateToQString(excludeText.c_str()));
	if (markModified)
	{
		m_pOkButton->setEnabled(true);
		m_pCancelButton->setText(tr("Cancel"));
	}
}

void CSmartObjectStateDialog::StoreResult()
{
	if (!m_bMultiple)
		return;
	string includeText;
	for (const string& name : m_positive) { if (!includeText.empty()) includeText += ','; includeText += name; }
	string excludeText;
	for (const string& name : m_negative) { if (!excludeText.empty()) excludeText += ','; excludeText += name; }
	m_sSOState = includeText;
	if (!excludeText.empty()) { m_sSOState += '-'; m_sSOState += excludeText; }
}

void CSmartObjectStateDialog::OnEditBtn()
{
	QTreeWidgetItem* pItem = m_pTree->currentItem();
	if (!IsStateItem(pItem))
		return;
	const string name = StateToString(pItem->text(0));
	auto it = CSOLibrary::FindState(name.c_str());
	if (it == CSOLibrary::GetStates().end())
		return;
	CItemDescriptionDlg dlg(this, false, false, true);
	dlg.m_sCaption = "Edit Smart Object State";
	dlg.m_sItemCaption = "State &name:";
	dlg.m_sItemEdit = name;
	dlg.m_sDescription = it->description;
	dlg.m_sLocation = it->location;
	if (dlg.DoModal() == QDialog::Accepted && CSOLibrary::StartEditing())
	{
		it->description = dlg.m_sDescription.c_str();
		it->location = dlg.m_sLocation.c_str();
		Refresh();
		if (QTreeWidgetItem* pUpdated = FindItem(name.c_str())) m_pTree->setCurrentItem(pUpdated);
		m_pOkButton->setEnabled(true);
		m_pCancelButton->setText(tr("Cancel"));
	}
}

void CSmartObjectStateDialog::OnNewBtn()
{
	CItemDescriptionDlg dlg(this, true, false, true);
	dlg.m_sCaption = "New State";
	dlg.m_sItemCaption = "State &name:";
	QTreeWidgetItem* pCurrent = m_pTree->currentItem();
	if (IsStateItem(pCurrent)) pCurrent = pCurrent->parent();
	QStringList parts;
	for (; pCurrent; pCurrent = pCurrent->parent()) parts.prepend(pCurrent->text(0));
	dlg.m_sLocation = StateToString(parts.join(QLatin1Char('/')));
	if (dlg.DoModal() != QDialog::Accepted || !CSOLibrary::StartEditing())
		return;
	if (CSOLibrary::FindState(dlg.m_sItemEdit.c_str()) != CSOLibrary::GetStates().end())
	{
		CQuestionDialog::SWarning(tr("Smart Object State"), tr("Entered state name already exists. A duplicate state cannot be created."));
		return;
	}
	CSOLibrary::AddState(dlg.m_sItemEdit.c_str(), dlg.m_sDescription.c_str(), dlg.m_sLocation.c_str());
	Refresh();
	if (QTreeWidgetItem* pNewItem = FindItem(dlg.m_sItemEdit.c_str())) m_pTree->setCurrentItem(pNewItem);
	m_pOkButton->setEnabled(true);
	m_pCancelButton->setText(tr("Cancel"));
}
