// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "SelectEntityClsDialog.h"

#include "Objects/EntityScript.h"

#include <QDialogButtonBox>
#include <QHash>
#include <QPushButton>
#include <QRegularExpression>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
constexpr int EntityClassRole = Qt::UserRole;
}

CSelectEntityClsDialog::CSelectEntityClsDialog(QWidget* pParent)
	: CEditorDialog(QStringLiteral("SelectEntityClass"), pParent)
	, m_pTree(new QTreeWidget(this))
	, m_pButtons(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
	setWindowTitle(tr("Select Entity Class"));
	resize(420, 520);

	m_pTree->setHeaderHidden(true);
	m_pTree->setIndentation(16);
	m_pTree->setSelectionMode(QAbstractItemView::SingleSelection);

	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(m_pTree);
	pLayout->addWidget(m_pButtons);
	setLayout(pLayout);

	connect(m_pTree, &QTreeWidget::currentItemChanged, this,
		[this](QTreeWidgetItem* pCurrent, QTreeWidgetItem*) { OnSelectionChanged(pCurrent); });
	connect(m_pTree, &QTreeWidget::itemDoubleClicked, this,
		[this](QTreeWidgetItem* pItem, int)
		{
			OnSelectionChanged(pItem);
			if (!m_entityClass.empty())
				accept();
		});
	connect(m_pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(m_pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	m_pButtons->button(QDialogButtonBox::Ok)->setEnabled(false);
	ReloadEntities();
}

int CSelectEntityClsDialog::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CSelectEntityClsDialog::ReloadEntities()
{
	m_pTree->clear();
	m_entityClass.clear();
	QHash<QString, QTreeWidgetItem*> folders;

	CEntityScriptRegistry::Instance()->IterateOverScripts([this, &folders](CEntityScript& script)
	{
		if (!script.IsUsable())
			return;

		string classFile = script.GetFile();
		classFile.Replace("Scripts\\Default\\Entities\\", "");
		const QStringList pathParts = QString::fromLocal8Bit(classFile.c_str()).split(
			QRegularExpression(QStringLiteral("[\\\\/]")), QString::SkipEmptyParts);

		QTreeWidgetItem* pParent = nullptr;
		QString folderPath;
		for (int index = 0; index + 1 < pathParts.size(); ++index)
		{
			folderPath += pathParts[index] + QLatin1Char('/');
			auto it = folders.constFind(folderPath);
			if (it != folders.constEnd())
			{
				pParent = it.value();
				continue;
			}

			auto* pFolder = pParent
				? new QTreeWidgetItem(pParent, QStringList(pathParts[index]))
				: new QTreeWidgetItem(m_pTree, QStringList(pathParts[index]));
			folders.insert(folderPath, pFolder);
			pParent = pFolder;
		}

		const QString entityName = QString::fromLocal8Bit(script.GetName());
		auto* pEntity = pParent
			? new QTreeWidgetItem(pParent, QStringList(entityName))
			: new QTreeWidgetItem(m_pTree, QStringList(entityName));
		pEntity->setData(0, EntityClassRole, entityName);
		QFont font = pEntity->font(0);
		font.setBold(true);
		pEntity->setFont(0, font);
	});

	m_pTree->sortItems(0, Qt::AscendingOrder);
}

void CSelectEntityClsDialog::OnSelectionChanged(QTreeWidgetItem* pItem)
{
	const QString entityClass = pItem ? pItem->data(0, EntityClassRole).toString() : QString();
	m_entityClass = entityClass.toLocal8Bit().constData();
	m_pButtons->button(QDialogButtonBox::Ok)->setEnabled(!m_entityClass.empty());
}
