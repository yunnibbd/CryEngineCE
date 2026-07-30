// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "ItemDescriptionDlg.h"
#include "SmartObjectLibrary.h"
#include "SmartObjectClassDialog.h"
#include "Controls/QuestionDialog.h"
#include "IResourceSelectorHost.h"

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
QString ClassToQString(const char* value)
{
	return QString::fromLocal8Bit(value ? value : "");
}

string ClassToString(const QString& value)
{
	return string(value.toLocal8Bit().constData());
}
}

CSmartObjectClassDialog::CSmartObjectClassDialog(QWidget* pParent, bool multi)
	: CEditorDialog(QStringLiteral("SmartObjectClass"), pParent)
	, m_bMultiple(multi)
	, m_bEnableOK(false)
	, m_pTree(new QTreeWidget(this))
	, m_pDescription(new QLabel(this))
	, m_pSelectionList(new QLabel(this))
	, m_pEditButton(new QPushButton(tr("&Edit..."), this))
	, m_pOkButton(nullptr)
	, m_pCancelButton(nullptr)
{
	setWindowTitle(m_bMultiple ? tr("Smart Object Classes") : tr("Smart Object Class"));
	m_pTree->setHeaderHidden(true);
	m_pTree->setSortingEnabled(true);
	m_pDescription->setWordWrap(true);
	m_pDescription->setFrameShape(QFrame::StyledPanel);
	m_pDescription->setMinimumHeight(64);
	m_pSelectionList->setWordWrap(true);
	m_pSelectionList->setFrameShape(QFrame::StyledPanel);
	m_pSelectionList->setMinimumHeight(48);
	m_pSelectionList->setVisible(m_bMultiple);

	auto* pNewButton = new QPushButton(tr("&New..."), this);
	auto* pRefreshButton = new QPushButton(tr("Re&fresh"), this);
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
	pLayout->addWidget(new QLabel(m_bMultiple ? tr("&Choose Smart Object Classes:") : tr("&Choose Smart Object Class:"), this));
	pLayout->addLayout(pTreeLayout, 1);
	pLayout->addWidget(new QLabel(tr("Description:"), this));
	pLayout->addWidget(m_pDescription);
	pLayout->addWidget(m_pSelectionList);
	pLayout->addWidget(pButtons);

	connect(m_pTree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem*, QTreeWidgetItem*) { UpdateSelection(); });
	connect(m_pTree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* pItem, int) { OnItemChanged(pItem); });
	connect(m_pTree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* pItem, int)
	{
		if (!IsClassItem(pItem))
			return;
		if (!m_bMultiple)
			done(QDialog::Accepted);
		else
			pItem->setCheckState(0, pItem->checkState(0) == Qt::Checked ? Qt::Unchecked : Qt::Checked);
	});
	connect(pNewButton, &QPushButton::clicked, this, &CSmartObjectClassDialog::OnNewBtn);
	connect(m_pEditButton, &QPushButton::clicked, this, &CSmartObjectClassDialog::OnEditBtn);
	connect(pRefreshButton, &QPushButton::clicked, this, &CSmartObjectClassDialog::Refresh);
	connect(pButtons, &QDialogButtonBox::accepted, this, [this]() { done(QDialog::Accepted); });
	connect(pButtons, &QDialogButtonBox::rejected, this, [this]() { done(QDialog::Rejected); });

	resize(520, m_bMultiple ? 620 : 540);
}

int CSmartObjectClassDialog::DoModal()
{
	Refresh();
	return exec();
}

bool CSmartObjectClassDialog::IsClassItem(const QTreeWidgetItem* pItem) const
{
	return pItem && pItem->data(0, Qt::UserRole).toBool();
}

QTreeWidgetItem* CSmartObjectClassDialog::AddItem(const char* name, const char* location, QHash<QString, QTreeWidgetItem*>& folders)
{
	QTreeWidgetItem* pParent = nullptr;
	QString path;
	for (const QString& part : ClassToQString(location).split(QLatin1Char('/'), QString::SkipEmptyParts))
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
	pItem->setText(0, ClassToQString(name));
	pItem->setData(0, Qt::UserRole, true);
	if (m_bMultiple)
		pItem->setCheckState(0, Qt::Unchecked);
	m_itemsByName.insert(ClassToQString(name).toLower(), pItem);
	return pItem;
}

QTreeWidgetItem* CSmartObjectClassDialog::FindItem(const char* name) const
{
	return m_itemsByName.value(ClassToQString(name).toLower(), nullptr);
}

void CSmartObjectClassDialog::Refresh()
{
	QSignalBlocker blocker(m_pTree);
	m_pTree->clear();
	m_itemsByName.clear();
	m_setClasses.clear();

	if (m_bMultiple)
	{
		const QStringList tokens = ClassToQString(m_sSOClass.c_str()).split(
			QRegExp(QStringLiteral("[ !\\\"#$%&'()*+,\\-./:;<=>?@\\[\\]\\\\^`{|}~]+")), QString::SkipEmptyParts);
		for (const QString& tokenText : tokens)
		{
			const string token = ClassToString(tokenText);
			if (!CItemDescriptionDlg::ValidateItem(token.c_str()))
				continue;
			if (CSOLibrary::FindClass(token.c_str()) == CSOLibrary::GetClasses().end())
				CSOLibrary::AddClass(token.c_str(), "", "", "");
			m_setClasses.insert(token);
		}
	}

	QHash<QString, QTreeWidgetItem*> folders;
	for (auto it = CSOLibrary::GetClasses().begin(); it != CSOLibrary::GetClasses().end(); ++it)
		AddItem(it->name.c_str(), it->location.c_str(), folders);

	QTreeWidgetItem* pSelected = nullptr;
	if (m_bMultiple)
	{
		for (const string& name : m_setClasses)
		{
			if (QTreeWidgetItem* pItem = FindItem(name.c_str()))
			{
				pItem->setCheckState(0, Qt::Checked);
				QFont font = pItem->font(0);
				font.setBold(true);
				pItem->setFont(0, font);
				pSelected = pItem;
			}
		}
		UpdateCheckedClasses(false);
	}
	else
	{
		pSelected = FindItem(m_sSOClass.c_str());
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
	m_pEditButton->setEnabled(IsClassItem(pSelected));
	m_pOkButton->setEnabled(m_bEnableOK);
	m_pCancelButton->setText(m_bEnableOK ? tr("Cancel") : tr("Close"));

	if (IsClassItem(pSelected))
	{
		auto it = CSOLibrary::FindClass(ClassToString(pSelected->text(0)).c_str());
		m_pDescription->setText(it != CSOLibrary::GetClasses().end() ? ClassToQString(it->description.c_str()) : QString());
	}
	else
	{
		m_pDescription->clear();
	}
}

void CSmartObjectClassDialog::UpdateSelection()
{
	QTreeWidgetItem* pItem = m_pTree->currentItem();
	const bool isClass = IsClassItem(pItem);
	m_pEditButton->setEnabled(isClass);
	if (!isClass)
	{
		m_pDescription->clear();
		return;
	}

	const string name = ClassToString(pItem->text(0));
	auto it = CSOLibrary::FindClass(name.c_str());
	m_pDescription->setText(it != CSOLibrary::GetClasses().end() ? ClassToQString(it->description.c_str()) : QString());
	if (!m_bMultiple)
	{
		if (QTreeWidgetItem* pOldItem = FindItem(m_sSOClass.c_str()))
		{
			QFont oldFont = pOldItem->font(0);
			oldFont.setBold(false);
			pOldItem->setFont(0, oldFont);
		}
		m_sSOClass = name;
		QFont font = pItem->font(0);
		font.setBold(true);
		pItem->setFont(0, font);
		setWindowTitle(tr("Smart Object Class: %1").arg(pItem->text(0)));
		m_pOkButton->setEnabled(true);
		m_pCancelButton->setText(tr("Cancel"));
	}
}

void CSmartObjectClassDialog::OnItemChanged(QTreeWidgetItem* pItem)
{
	if (!m_bMultiple || !IsClassItem(pItem))
		return;
	const string name = ClassToString(pItem->text(0));
	if (pItem->checkState(0) == Qt::Checked)
		m_setClasses.insert(name);
	else
		m_setClasses.erase(name);
	QFont font = pItem->font(0);
	font.setBold(pItem->checkState(0) == Qt::Checked);
	pItem->setFont(0, font);
	UpdateCheckedClasses(true);
}

void CSmartObjectClassDialog::UpdateCheckedClasses(bool markModified)
{
	m_sSOClass.clear();
	for (const string& name : m_setClasses)
	{
		if (!m_sSOClass.empty())
			m_sSOClass += ", ";
		m_sSOClass += name;
	}
	m_pSelectionList->setText(ClassToQString(m_sSOClass.c_str()));
	if (markModified)
	{
		m_pOkButton->setEnabled(true);
		m_pCancelButton->setText(tr("Cancel"));
	}
}

void CSmartObjectClassDialog::OnEditBtn()
{
	QTreeWidgetItem* pItem = m_pTree->currentItem();
	if (!IsClassItem(pItem))
		return;
	const string name = ClassToString(pItem->text(0));
	auto it = CSOLibrary::FindClass(name.c_str());
	if (it == CSOLibrary::GetClasses().end())
		return;

	CItemDescriptionDlg dlg(this, false, false, true, true);
	dlg.m_sCaption = "Edit Smart Object Class";
	dlg.m_sItemCaption = "Class &name:";
	dlg.m_sItemEdit = name;
	dlg.m_sDescription = it->description;
	dlg.m_sLocation = it->location;
	dlg.m_sTemplate = it->templateName;
	if (dlg.DoModal() == QDialog::Accepted && CSOLibrary::StartEditing())
	{
		it->description = dlg.m_sDescription.c_str();
		it->location = dlg.m_sLocation.c_str();
		it->templateName = dlg.m_sTemplate.c_str();
		it->pClassTemplateData = dlg.m_sTemplate.empty() ? nullptr : CSOLibrary::FindClassTemplate(dlg.m_sTemplate.c_str());
		CSOLibrary::InvalidateSOEntities();
		Refresh();
		if (QTreeWidgetItem* pUpdated = FindItem(name.c_str()))
			m_pTree->setCurrentItem(pUpdated);
		m_pOkButton->setEnabled(true);
		m_pCancelButton->setText(tr("Cancel"));
	}
}

void CSmartObjectClassDialog::OnNewBtn()
{
	CItemDescriptionDlg dlg(this, true, false, true, true);
	dlg.m_sCaption = "New Class";
	dlg.m_sItemCaption = "Class &name:";
	QTreeWidgetItem* pCurrent = m_pTree->currentItem();
	if (IsClassItem(pCurrent))
		pCurrent = pCurrent->parent();
	QStringList locationParts;
	for (; pCurrent; pCurrent = pCurrent->parent())
		locationParts.prepend(pCurrent->text(0));
	dlg.m_sLocation = ClassToString(locationParts.join(QLatin1Char('/')));

	if (dlg.DoModal() != QDialog::Accepted || !CSOLibrary::StartEditing())
		return;
	if (CSOLibrary::FindClass(dlg.m_sItemEdit.c_str()) != CSOLibrary::GetClasses().end())
	{
		CQuestionDialog::SWarning(tr("Smart Object Class"), tr("Entered class name already exists. A duplicate class cannot be created."));
		return;
	}

	CSOLibrary::AddClass(dlg.m_sItemEdit.c_str(), dlg.m_sDescription.c_str(), dlg.m_sLocation.c_str(), dlg.m_sTemplate.c_str());
	Refresh();
	if (QTreeWidgetItem* pNewItem = FindItem(dlg.m_sItemEdit.c_str()))
		m_pTree->setCurrentItem(pNewItem);
	m_pOkButton->setEnabled(true);
	m_pCancelButton->setText(tr("Cancel"));
}

namespace
{
SResourceSelectionResult ShowDialog(const SResourceSelectorContext& context, const char* szPreviousValue)
{
	CSmartObjectClassDialog dialog(nullptr, true);
	dialog.SetSOClass(szPreviousValue);
	const bool accepted = dialog.DoModal() == QDialog::Accepted;
	SResourceSelectionResult result{ accepted, szPreviousValue };
	if (accepted)
		result.selectedResource = dialog.GetSOClass();
	return result;
}

REGISTER_RESOURCE_SELECTOR("SmartObjectClasses", ShowDialog, "")
}
