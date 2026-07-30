// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "GenericSelectItemDialog.h"

#include <QDialogButtonBox>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
QString ToQString(const string& value)
{
	return QString::fromUtf8(value.c_str());
}

const CGenericSelectItemDialog::SItem* ItemFromData(const QVariant& data)
{
	return reinterpret_cast<const CGenericSelectItemDialog::SItem*>(data.value<quintptr>());
}
}

CGenericSelectItemDialog::CGenericSelectItemDialog(QWidget* pParent)
	: CEditorDialog(QStringLiteral("GenericSelectItem"), pParent)
	, m_mode(eMODE_LIST)
	, m_bSet(false)
	, m_bAllowNew(false)
	, m_bShowDesc(true)
	, m_pTree(new QTreeWidget(this))
	, m_pList(new QListWidget(this))
	, m_pDescription(new QLabel(this))
	, m_pNewButton(new QPushButton(tr("New..."), this))
{
	m_title = "Please choose...";

	m_pTree->setHeaderHidden(true);
	m_pTree->setSortingEnabled(true);
	m_pList->setSortingEnabled(true);
	m_pDescription->setWordWrap(true);
	m_pDescription->setTextInteractionFlags(Qt::TextSelectableByMouse);
	m_pDescription->setMinimumHeight(48);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pButtonLayout = new QHBoxLayout;
	pButtonLayout->addWidget(m_pNewButton);
	pButtonLayout->addStretch(1);
	pButtonLayout->addWidget(pButtons);

	auto* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(m_pTree, 1);
	pLayout->addWidget(m_pList, 1);
	pLayout->addWidget(m_pDescription);
	pLayout->addLayout(pButtonLayout);

	connect(m_pTree, &QTreeWidget::itemSelectionChanged, this, &CGenericSelectItemDialog::OnTreeSelectionChanged);
	connect(m_pTree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem*, int)
	{
		if (!m_selectedItem.empty())
			accept();
	});
	connect(m_pList, &QListWidget::itemSelectionChanged, this, &CGenericSelectItemDialog::OnListSelectionChanged);
	connect(m_pList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*)
	{
		if (!m_selectedItem.empty())
			accept();
	});
	connect(m_pNewButton, &QPushButton::clicked, this, [this]() { done(NewItemResult); });
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	resize(460, 520);
}

int CGenericSelectItemDialog::DoModal()
{
	OnInitDialog();
	return exec();
}

bool CGenericSelectItemDialog::OnInitDialog()
{
	setWindowTitle(ToQString(m_title));
	m_pTree->setVisible(m_mode == eMODE_TREE);
	m_pList->setVisible(m_mode == eMODE_LIST);
	m_pNewButton->setVisible(m_bAllowNew);
	m_pDescription->setVisible(m_bShowDesc);

	if (!m_bSet)
		GetItems(m_items);
	ReloadItems();

	if (m_mode == eMODE_TREE)
		m_pTree->setFocus();
	else
		m_pList->setFocus();
	return false;
}

void CGenericSelectItemDialog::GetItems(std::vector<SItem>& outItems)
{
}

void CGenericSelectItemDialog::ReloadTree()
{
	m_pTree->clear();
	QHash<QString, QTreeWidgetItem*> folders;
	QTreeWidgetItem* pSelectedItem = nullptr;
	QString separators = QStringLiteral("\\/.") + ToQString(m_treeSeparator);

	for (const SItem& item : m_items)
	{
		QString path = ToQString(item.name);
		for (const QChar separator : separators)
			path.replace(separator, QLatin1Char('/'));
		const QStringList parts = path.split(QLatin1Char('/'), QString::SkipEmptyParts);
		if (parts.isEmpty())
			continue;

		QTreeWidgetItem* pParent = nullptr;
		QString folderPath;
		for (int index = 0; index + 1 < parts.size(); ++index)
		{
			folderPath += parts[index].toLower() + QLatin1Char('/');
			QTreeWidgetItem* pFolder = folders.value(folderPath, nullptr);
			if (!pFolder)
			{
				pFolder = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTree);
				pFolder->setText(0, parts[index]);
				folders.insert(folderPath, pFolder);
			}
			pParent = pFolder;
		}

		auto* pLeaf = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pTree);
		pLeaf->setText(0, parts.back());
		pLeaf->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(&item)));
		if (!m_preselect.empty() && ToQString(m_preselect).compare(ToQString(item.name), Qt::CaseInsensitive) == 0)
			pSelectedItem = pLeaf;
	}

	m_pTree->sortItems(0, Qt::AscendingOrder);
	m_pTree->expandToDepth(0);
	if (pSelectedItem)
	{
		m_pTree->setCurrentItem(pSelectedItem);
		m_pTree->scrollToItem(pSelectedItem);
	}
}

void CGenericSelectItemDialog::ReloadItems()
{
	m_selectedItem.clear();
	m_selectedDesc.clear();
	if (m_mode == eMODE_TREE)
	{
		ReloadTree();
	}
	else
	{
		m_pList->clear();
		QListWidgetItem* pSelectedItem = nullptr;
		for (const SItem& item : m_items)
		{
			auto* pListItem = new QListWidgetItem(ToQString(item.name), m_pList);
			pListItem->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(&item)));
			if (!m_preselect.empty() && ToQString(m_preselect).compare(ToQString(item.name), Qt::CaseInsensitive) == 0)
				pSelectedItem = pListItem;
		}
		if (pSelectedItem)
			m_pList->setCurrentItem(pSelectedItem);
	}
	ItemSelected();
}

void CGenericSelectItemDialog::OnTreeSelectionChanged()
{
	const QTreeWidgetItem* pTreeItem = m_pTree->currentItem();
	const SItem* pItem = pTreeItem ? ItemFromData(pTreeItem->data(0, Qt::UserRole)) : nullptr;
	if (pItem)
	{
		m_selectedItem = pItem->name;
		m_selectedDesc = pItem->desc;
		for (size_t pos = 0; (pos = m_selectedDesc.find("\\n", pos)) != string::npos; pos += 2)
			m_selectedDesc.replace(pos, 2, "\r\n");
	}
	else
	{
		m_selectedItem.clear();
		m_selectedDesc.clear();
	}
	ItemSelected();
}

void CGenericSelectItemDialog::OnListSelectionChanged()
{
	const QListWidgetItem* pListItem = m_pList->currentItem();
	const SItem* pItem = pListItem ? ItemFromData(pListItem->data(Qt::UserRole)) : nullptr;
	if (pItem)
	{
		m_selectedItem = pItem->name;
		m_selectedDesc = pItem->desc;
		for (size_t pos = 0; (pos = m_selectedDesc.find("\\n", pos)) != string::npos; pos += 2)
			m_selectedDesc.replace(pos, 2, "\r\n");
	}
	else
	{
		m_selectedItem.clear();
		m_selectedDesc.clear();
	}
	ItemSelected();
}

string CGenericSelectItemDialog::GetSelectedItem()
{
	return m_selectedItem;
}

void CGenericSelectItemDialog::SetDescriptionText(const string& text)
{
	m_pDescription->setText(ToQString(text));
}

void CGenericSelectItemDialog::ItemSelected()
{
	if (m_selectedItem.empty())
		SetDescriptionText("<Nothing selected>");
	else if (m_selectedDesc.empty())
		SetDescriptionText(m_selectedItem);
	else
		SetDescriptionText(m_selectedDesc);
}
