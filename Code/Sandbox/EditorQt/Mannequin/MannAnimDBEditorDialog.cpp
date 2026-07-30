// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannAnimDBEditorDialog.h"
#include "MannNewSubADBFilterDialog.h"
#include "MannequinDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

CMannAnimDBEditorDialog::CMannAnimDBEditorDialog(IAnimationDatabase* pAnimDB, QWidget* pParent)
	: CEditorDialog(QStringLiteral("MannequinAnimDBEditor"), pParent)
	, m_animDB(pAnimDB)
	, m_pAdbTree(new QTreeWidget(this))
	, m_pEditContext(new QPushButton(tr("Edit"), this))
	, m_pCloneContext(new QPushButton(tr("Clone"), this))
	, m_pDeleteContext(new QPushButton(tr("Delete"), this))
	, m_pMoveUp(new QPushButton(tr("Move Up"), this))
	, m_pMoveDown(new QPushButton(tr("Move Down"), this))
{
	CRY_ASSERT(m_animDB);
	setWindowTitle(tr("Animation Database Editor"));
	m_pAdbTree->setHeaderHidden(true);

	auto* pNewContext = new QPushButton(tr("New"), this);
	auto* pTopButtons = new QHBoxLayout;
	pTopButtons->addWidget(pNewContext);
	pTopButtons->addWidget(m_pEditContext);
	pTopButtons->addWidget(m_pCloneContext);
	pTopButtons->addWidget(m_pDeleteContext);
	pTopButtons->addStretch(1);

	auto* pCloseButtons = new QDialogButtonBox(QDialogButtonBox::Ok, this);
	auto* pBottomButtons = new QHBoxLayout;
	pBottomButtons->addWidget(m_pMoveUp);
	pBottomButtons->addWidget(m_pMoveDown);
	pBottomButtons->addStretch(1);
	pBottomButtons->addWidget(pCloseButtons);

	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pTopButtons);
	pLayout->addWidget(m_pAdbTree, 1);
	pLayout->addLayout(pBottomButtons);

	connect(m_pAdbTree, &QTreeWidget::itemSelectionChanged, this, &CMannAnimDBEditorDialog::EnableControls);
	connect(pNewContext, &QPushButton::clicked, this, &CMannAnimDBEditorDialog::OnNewContext);
	connect(m_pEditContext, &QPushButton::clicked, this, &CMannAnimDBEditorDialog::OnEditContext);
	connect(m_pCloneContext, &QPushButton::clicked, this, &CMannAnimDBEditorDialog::OnCloneAndEditContext);
	connect(m_pDeleteContext, &QPushButton::clicked, this, &CMannAnimDBEditorDialog::OnDeleteContext);
	connect(m_pMoveUp, &QPushButton::clicked, this, &CMannAnimDBEditorDialog::OnMoveUp);
	connect(m_pMoveDown, &QPushButton::clicked, this, &CMannAnimDBEditorDialog::OnMoveDown);
	connect(pCloseButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);

	CMannequinDialog::GetCurrentInstance()->FragmentEditor()->TrackPanel()->FlushChanges();
	PopulateSubADBTree();
	EnableControls();
	resize(660, 620);
}

CMannAnimDBEditorDialog::~CMannAnimDBEditorDialog()
{
	CMannequinDialog::GetCurrentInstance()->LoadNewPreviewFile(nullptr);
	CMannequinDialog::GetCurrentInstance()->StopEditingFragment();
}

int CMannAnimDBEditorDialog::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CMannAnimDBEditorDialog::EnableControls()
{
	const bool selected = GetSelectedSubADB() != nullptr;
	m_pEditContext->setEnabled(selected);
	m_pCloneContext->setEnabled(selected);
	m_pDeleteContext->setEnabled(selected);
	m_pMoveUp->setEnabled(selected);
	m_pMoveDown->setEnabled(selected);
}

void CMannAnimDBEditorDialog::PopulateTreeSubADBFilters(SMiniSubADB& miniSubADB, QTreeWidgetItem* pParent)
{
	auto* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(m_pAdbTree);
	pItem->setText(0, QString::fromLocal8Bit(PathUtil::GetFile(miniSubADB.filename)));
	pItem->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(&miniSubADB)));
	for (SMiniSubADB& child : miniSubADB.vSubADBs)
		PopulateTreeSubADBFilters(child, pItem);
}

void CMannAnimDBEditorDialog::PopulateSubADBTree()
{
	m_pAdbTree->clear();
	RefreshMiniSubADBs();
	for (SMiniSubADB& subADB : m_vSubADBs)
		PopulateTreeSubADBFilters(subADB, nullptr);
	m_pAdbTree->expandAll();
	EnableControls();
}

void CMannAnimDBEditorDialog::RefreshMiniSubADBs()
{
	m_animDB->GetSubADBFragmentFilters(m_vSubADBs);
}

SMiniSubADB* CMannAnimDBEditorDialog::GetSelectedSubADB() const
{
	const QTreeWidgetItem* pItem = m_pAdbTree->currentItem();
	return pItem ? reinterpret_cast<SMiniSubADB*>(pItem->data(0, Qt::UserRole).value<quintptr>()) : nullptr;
}

void CMannAnimDBEditorDialog::SelectByFilename(const string& filename)
{
	const QString leaf = QString::fromLocal8Bit(PathUtil::GetFile(filename.c_str()));
	const QList<QTreeWidgetItem*> items = m_pAdbTree->findItems(leaf, Qt::MatchExactly | Qt::MatchRecursive);
	if (!items.isEmpty())
		m_pAdbTree->setCurrentItem(items.front());
}

void CMannAnimDBEditorDialog::OnNewContext()
{
	const QTreeWidgetItem* pSelected = m_pAdbTree->currentItem();
	const string parent = pSelected ? pSelected->text(0).toLocal8Bit().constData() : m_animDB->GetFilename();
	CMannNewSubADBFilterDialog dialog(nullptr, m_animDB, parent, CMannNewSubADBFilterDialog::eContextDialog_New, nullptr);
	if (dialog.DoModal() == IDOK)
		PopulateSubADBTree();
}

void CMannAnimDBEditorDialog::OnEditContext()
{
	QTreeWidgetItem* pSelected = m_pAdbTree->currentItem();
	if (!pSelected)
		return;
	const string parent = pSelected->parent() ? pSelected->parent()->text(0).toLocal8Bit().constData() : m_animDB->GetFilename();
	CMannNewSubADBFilterDialog dialog(GetSelectedSubADB(), m_animDB, parent, CMannNewSubADBFilterDialog::eContextDialog_Edit, nullptr);
	if (dialog.DoModal() == IDOK)
		PopulateSubADBTree();
}

void CMannAnimDBEditorDialog::OnCloneAndEditContext()
{
	QTreeWidgetItem* pSelected = m_pAdbTree->currentItem();
	if (!pSelected)
		return;
	const string parent = pSelected->parent() ? pSelected->parent()->text(0).toLocal8Bit().constData() : m_animDB->GetFilename();
	CMannNewSubADBFilterDialog dialog(GetSelectedSubADB(), m_animDB, parent, CMannNewSubADBFilterDialog::eContextDialog_CloneAndEdit, nullptr);
	if (dialog.DoModal() == IDOK)
		PopulateSubADBTree();
}

void CMannAnimDBEditorDialog::OnDeleteContext()
{
	if (SMiniSubADB* pSelected = GetSelectedSubADB())
	{
		m_animDB->DeleteSubADBFilter(string(PathUtil::GetFile(pSelected->filename.c_str())));
		PopulateSubADBTree();
	}
}

void CMannAnimDBEditorDialog::OnMoveUp()
{
	if (SMiniSubADB* pSelected = GetSelectedSubADB())
	{
		const string filename = pSelected->filename;
		m_animDB->MoveSubADBFilter(filename, true);
		PopulateSubADBTree();
		SelectByFilename(filename);
	}
}

void CMannAnimDBEditorDialog::OnMoveDown()
{
	if (SMiniSubADB* pSelected = GetSelectedSubADB())
	{
		const string filename = pSelected->filename;
		m_animDB->MoveSubADBFilter(filename, false);
		PopulateSubADBTree();
		SelectByFilename(filename);
	}
}
