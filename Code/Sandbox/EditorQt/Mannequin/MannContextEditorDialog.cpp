// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannContextEditorDialog.h"
#include "MannequinDialog.h"
#include "MannNewContextDialog.h"
#include "Controls/MannImportBackgroundDialog.h"

#include <Util/FileUtil.h>
#include <CryString/StringUtils.h>

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
enum EContextReportColumn
{
	CONTEXTCOLUMN_INDEX,
	CONTEXTCOLUMN_NAME,
	CONTEXTCOLUMN_ENABLED,
	CONTEXTCOLUMN_DATABASE,
	CONTEXTCOLUMN_CONTEXTID,
	CONTEXTCOLUMN_TAGS,
	CONTEXTCOLUMN_FRAGTAGS,
	CONTEXTCOLUMN_MODEL,
	CONTEXTCOLUMN_ATTACHMENT,
	CONTEXTCOLUMN_ATTACHMENTCONTEXT,
	CONTEXTCOLUMN_ATTACHMENTHELPER,
	CONTEXTCOLUMN_STARTPOSITION,
	CONTEXTCOLUMN_STARTROTATION,
	CONTEXTCOLUMN_SLAVE_CONTROLLER_DEF,
	CONTEXTCOLUMN_SLAVE_DATABASE,
	CONTEXTCOLUMN_COUNT
};

QString ToQString(const char* szText)
{
	return QString::fromUtf8(szText ? szText : "");
}

QString VecToString(const Vec3& value)
{
	return QStringLiteral("%1, %2, %3").arg(value.x).arg(value.y).arg(value.z);
}

QString AngToString(const Ang3& value)
{
	return QStringLiteral("%1, %2, %3").arg(value.x).arg(value.y).arg(value.z);
}

const char* OBJECT_WHITELIST[] =
{
	"Brush",
	"Entity",
	"PrefabInstance",
	"Solid",
	"TagPoint"
};

const char* ENTITY_WHITELIST[] =
{
	"RigidBodyEx",
	"Light",
	"Switch"
};

bool IsObjectWhiteListed(const char* objectType)
{
	for (const char* szType : OBJECT_WHITELIST)
	{
		if (strcmp(szType, objectType) == 0)
			return true;
	}
	return false;
}

bool IsEntityWhiteListed(const char* entityClass)
{
	for (const char* szClass : ENTITY_WHITELIST)
	{
		if (strcmp(szClass, entityClass) == 0)
			return true;
	}
	return false;
}

void StripBackgroundXML(XmlNodeRef xmlRoot)
{
	if (!xmlRoot)
		return;

	for (int32 i = static_cast<int32>(xmlRoot->getChildCount()) - 1; i >= 0; --i)
	{
		XmlNodeRef xmlObject = xmlRoot->getChild(i);
		const char* szType = xmlObject->getAttr("Type");
		if (!IsObjectWhiteListed(szType))
		{
			xmlRoot->removeChild(xmlObject);
		}
		else if (strcmp(szType, "Entity") == 0)
		{
			const char* szEntityClass = xmlObject->getAttr("EntityClass");
			if (!IsEntityWhiteListed(szEntityClass))
				xmlRoot->removeChild(xmlObject);
		}
	}
}
}

CMannContextEditorDialog::CMannContextEditorDialog(QWidget* pParent)
	: CEditorDialog(QStringLiteral("MannequinContextEditor"), pParent)
	, m_pTree(new QTreeWidget(this))
	, m_pNewContext(new QPushButton(tr("New"), this))
	, m_pEditContext(new QPushButton(tr("Edit"), this))
	, m_pCloneContext(new QPushButton(tr("Clone"), this))
	, m_pDeleteContext(new QPushButton(tr("Delete"), this))
	, m_pMoveUp(new QPushButton(tr("Move Up"), this))
	, m_pMoveDown(new QPushButton(tr("Move Down"), this))
{
	CMannequinDialog::GetCurrentInstance()->FragmentEditor()->TrackPanel()->FlushChanges();

	setWindowTitle(tr("Preview Editor"));
	resize(1200, 600);

	m_pTree->setColumnCount(CONTEXTCOLUMN_COUNT);
	m_pTree->setHeaderLabels({ tr("Index"), tr("Name"), tr("Start On"), tr("Database"), tr("Context"),
	                           tr("Tags"), tr("FragTags"), tr("Model"), tr("Attachment"), tr("Att. Context"),
	                           tr("Att. Helper"), tr("Start Position"), tr("Start Rotation"),
	                           tr("Slave Controller Def"), tr("Slave Database") });
	m_pTree->setSelectionMode(QAbstractItemView::SingleSelection);
	m_pTree->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_pTree->setAlternatingRowColors(true);
	m_pTree->setUniformRowHeights(true);
	m_pTree->header()->setSectionResizeMode(QHeaderView::Interactive);
	m_pTree->header()->resizeSection(CONTEXTCOLUMN_INDEX, 55);
	m_pTree->header()->resizeSection(CONTEXTCOLUMN_NAME, 140);
	m_pTree->header()->resizeSection(CONTEXTCOLUMN_ENABLED, 70);
	m_pTree->header()->resizeSection(CONTEXTCOLUMN_DATABASE, 180);
	m_pTree->header()->resizeSection(CONTEXTCOLUMN_CONTEXTID, 120);

	auto* pActions = new QHBoxLayout;
	pActions->addWidget(m_pNewContext);
	pActions->addWidget(m_pEditContext);
	pActions->addWidget(m_pCloneContext);
	pActions->addWidget(m_pDeleteContext);
	pActions->addWidget(m_pMoveUp);
	pActions->addWidget(m_pMoveDown);
	auto* pImportBackground = new QPushButton(tr("Import Background"), this);
	pActions->addWidget(pImportBackground);
	pActions->addStretch();

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addLayout(pActions);
	pLayout->addWidget(m_pTree, 1);
	pLayout->addWidget(pButtons);

	connect(m_pNewContext, &QPushButton::clicked, this, &CMannContextEditorDialog::CreateContext);
	connect(m_pEditContext, &QPushButton::clicked, this, &CMannContextEditorDialog::EditSelectedContext);
	connect(m_pCloneContext, &QPushButton::clicked, this, &CMannContextEditorDialog::CloneSelectedContext);
	connect(m_pDeleteContext, &QPushButton::clicked, this, &CMannContextEditorDialog::DeleteSelectedContext);
	connect(m_pMoveUp, &QPushButton::clicked, this, [this]() { MoveSelectedContext(-1); });
	connect(m_pMoveDown, &QPushButton::clicked, this, [this]() { MoveSelectedContext(1); });
	connect(pImportBackground, &QPushButton::clicked, this, &CMannContextEditorDialog::ImportBackground);
	connect(m_pTree, &QTreeWidget::itemSelectionChanged, this, &CMannContextEditorDialog::EnableControls);
	connect(m_pTree, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* pItem, int) {
		if (pItem && pItem->parent())
			EditSelectedContext();
	});
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);

	PopulateReport();
}

CMannContextEditorDialog::~CMannContextEditorDialog()
{
	CMannequinDialog::GetCurrentInstance()->LoadNewPreviewFile(nullptr);
	CMannequinDialog::GetCurrentInstance()->StopEditingFragment();
}

int CMannContextEditorDialog::DoModal()
{
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CMannContextEditorDialog::PopulateReport()
{
	const QSignalBlocker blocker(m_pTree);
	m_pTree->clear();

	const SControllerDef* pControllerDef = CMannequinDialog::GetCurrentInstance()->Contexts()->m_controllerDef;
	SMannequinContexts* pContexts = CMannequinDialog::GetCurrentInstance()->Contexts();
	QMap<QString, QTreeWidgetItem*> groups;

	for (SScopeContextData& contextData : pContexts->m_contextData)
	{
		const QString contextName = contextData.contextID == CONTEXT_DATA_NONE
		  ? tr("No Context")
		  : ToQString(pControllerDef->m_scopeContexts.GetTagName(contextData.contextID));

		QTreeWidgetItem* pGroup = groups.value(contextName, nullptr);
		if (!pGroup)
		{
			pGroup = new QTreeWidgetItem(m_pTree, { contextName });
			pGroup->setFlags(Qt::ItemIsEnabled);
			QFont font = pGroup->font(0);
			font.setBold(true);
			pGroup->setFont(0, font);
			pGroup->setExpanded(true);
			groups.insert(contextName, pGroup);
		}

		CryStackStringT<char, 512> tags;
		pControllerDef->m_tags.FlagsToTagList(contextData.tags, tags);

		const char* szModelName = "";
		if (contextData.viewData[0].charInst)
			szModelName = contextData.viewData[0].charInst->GetFilePath();
		else if (contextData.viewData[0].pStatObj)
			szModelName = contextData.viewData[0].pStatObj->GetFilePath();

		QStringList values;
		values << QString::number(contextData.dataID)
		       << ToQString(contextData.name)
		       << (contextData.startActive ? tr("True") : tr("False"))
		       << ToQString(contextData.database ? contextData.database->GetFilename() : "")
		       << contextName
		       << ToQString(tags.c_str())
		       << ToQString(contextData.fragTags)
		       << ToQString(szModelName)
		       << ToQString(contextData.attachment)
		       << ToQString(contextData.attachmentContext)
		       << ToQString(contextData.attachmentHelper)
		       << VecToString(contextData.startLocation.t)
		       << AngToString(contextData.startRotationEuler)
		       << ToQString(contextData.pControllerDef ? contextData.pControllerDef->m_filename.c_str() : "")
		       << ToQString(contextData.pSlaveDatabase ? contextData.pSlaveDatabase->GetFilename() : "");

		auto* pItem = new QTreeWidgetItem(pGroup, values);
		pItem->setData(CONTEXTCOLUMN_INDEX, Qt::UserRole, contextData.dataID);
	}

	for (int i = 0; i < m_pTree->topLevelItemCount(); ++i)
	{
		QTreeWidgetItem* pGroup = m_pTree->topLevelItem(i);
		m_pTree->setFirstColumnSpanned(i, QModelIndex(), true);
		pGroup->setExpanded(true);
	}

	if (m_pTree->topLevelItemCount() > 0 && m_pTree->topLevelItem(0)->childCount() > 0)
		m_pTree->setCurrentItem(m_pTree->topLevelItem(0)->child(0));

	EnableControls();
}

QTreeWidgetItem* CMannContextEditorDialog::GetSelectedContextItem() const
{
	QTreeWidgetItem* pItem = m_pTree->currentItem();
	return pItem && pItem->parent() ? pItem : nullptr;
}

SScopeContextData* CMannContextEditorDialog::GetSelectedContext() const
{
	QTreeWidgetItem* pItem = GetSelectedContextItem();
	if (!pItem)
		return nullptr;

	const uint32 dataId = pItem->data(CONTEXTCOLUMN_INDEX, Qt::UserRole).toUInt();
	SMannequinContexts* pContexts = CMannequinDialog::GetCurrentInstance()->Contexts();
	auto it = std::find_if(pContexts->m_contextData.begin(), pContexts->m_contextData.end(),
	                       [dataId](const SScopeContextData& data) { return data.dataID == dataId; });
	return it != pContexts->m_contextData.end() ? &*it : nullptr;
}

void CMannContextEditorDialog::EnableControls()
{
	QTreeWidgetItem* pItem = GetSelectedContextItem();
	const bool hasSelection = pItem != nullptr;
	const int siblingIndex = hasSelection ? pItem->parent()->indexOfChild(pItem) : -1;
	const int siblingCount = hasSelection ? pItem->parent()->childCount() : 0;

	m_pEditContext->setEnabled(hasSelection);
	m_pCloneContext->setEnabled(hasSelection);
	m_pDeleteContext->setEnabled(hasSelection);
	m_pMoveUp->setEnabled(hasSelection && siblingIndex > 0);
	m_pMoveDown->setEnabled(hasSelection && siblingIndex + 1 < siblingCount);
}

void CMannContextEditorDialog::CreateContext()
{
	CMannNewContextDialog dialog(nullptr, CMannNewContextDialog::eContextDialog_New);
	if (dialog.DoModal() == IDOK)
		PopulateReport();
}

void CMannContextEditorDialog::EditSelectedContext()
{
	SScopeContextData* pData = GetSelectedContext();
	if (!pData)
		return;

	const uint32 dataId = pData->dataID;
	CMannNewContextDialog dialog(pData, CMannNewContextDialog::eContextDialog_Edit);
	if (dialog.DoModal() == IDOK)
	{
		PopulateReport();
		SetFocusedContext(dataId);
	}
}

void CMannContextEditorDialog::CloneSelectedContext()
{
	SScopeContextData* pData = GetSelectedContext();
	if (!pData)
		return;

	CMannNewContextDialog dialog(pData, CMannNewContextDialog::eContextDialog_CloneAndEdit);
	if (dialog.DoModal() == IDOK)
		PopulateReport();
}

void CMannContextEditorDialog::DeleteSelectedContext()
{
	SScopeContextData* pData = GetSelectedContext();
	if (!pData)
		return;

	const QString message = tr("Are you sure you want to delete \"%1\"?\nYou will not be able to undo this change.")
	                          .arg(ToQString(pData->name));
	if (QMessageBox::question(this, tr("CryMannequin"), message) != QMessageBox::Yes)
		return;

	SMannequinContexts* pContexts = CMannequinDialog::GetCurrentInstance()->Contexts();
	const uint32 dataId = pData->dataID;
	auto it = std::find_if(pContexts->m_contextData.begin(), pContexts->m_contextData.end(),
	                       [dataId](const SScopeContextData& data) { return data.dataID == dataId; });
	if (it != pContexts->m_contextData.end())
		pContexts->m_contextData.erase(it);
	PopulateReport();
}

void CMannContextEditorDialog::MoveSelectedContext(int offset)
{
	QTreeWidgetItem* pItem = GetSelectedContextItem();
	if (!pItem)
		return;

	const int siblingIndex = pItem->parent()->indexOfChild(pItem);
	const int targetIndex = siblingIndex + offset;
	if (targetIndex < 0 || targetIndex >= pItem->parent()->childCount())
		return;

	const uint32 selectedId = pItem->data(CONTEXTCOLUMN_INDEX, Qt::UserRole).toUInt();
	const uint32 targetId = pItem->parent()->child(targetIndex)->data(CONTEXTCOLUMN_INDEX, Qt::UserRole).toUInt();
	SMannequinContexts* pContexts = CMannequinDialog::GetCurrentInstance()->Contexts();
	auto selectedIt = std::find_if(pContexts->m_contextData.begin(), pContexts->m_contextData.end(),
	                               [selectedId](const SScopeContextData& data) { return data.dataID == selectedId; });
	auto targetIt = std::find_if(pContexts->m_contextData.begin(), pContexts->m_contextData.end(),
	                             [targetId](const SScopeContextData& data) { return data.dataID == targetId; });
	if (selectedIt == pContexts->m_contextData.end() || targetIt == pContexts->m_contextData.end())
		return;

	std::swap(*selectedIt, *targetIt);
	std::swap(selectedIt->dataID, targetIt->dataID);
	const uint32 newSelectedId = targetIt->dataID;
	PopulateReport();
	SetFocusedContext(newSelectedId);
	m_pTree->setFocus();
}

void CMannContextEditorDialog::SetFocusedContext(uint32 dataId)
{
	for (int groupIndex = 0; groupIndex < m_pTree->topLevelItemCount(); ++groupIndex)
	{
		QTreeWidgetItem* pGroup = m_pTree->topLevelItem(groupIndex);
		for (int childIndex = 0; childIndex < pGroup->childCount(); ++childIndex)
		{
			QTreeWidgetItem* pItem = pGroup->child(childIndex);
			if (pItem->data(CONTEXTCOLUMN_INDEX, Qt::UserRole).toUInt() == dataId)
			{
				m_pTree->setCurrentItem(pItem);
				m_pTree->scrollToItem(pItem);
				EnableControls();
				return;
			}
		}
	}
}

void CMannContextEditorDialog::ImportBackground()
{
	const char* setupFileFilter = "Select an object group file (*.grp)|*.grp";
	string filename;
	if (!CFileUtil::SelectSingleFile(EFILE_TYPE_ANY, filename, setupFileFilter, PathUtil::GetGameFolder().c_str()))
		return;

	XmlNodeRef xmlData = GetISystem()->LoadXmlFromFile(filename.c_str());
	if (!xmlData)
		return;

	StripBackgroundXML(xmlData);

	const uint32 numObjects = xmlData->getChildCount();
	std::vector<std::string> objectNames(numObjects);
	for (uint32 i = 0; i < numObjects; ++i)
		objectNames[i] = xmlData->getChild(i)->getAttr("Name");

	CMannImportBackgroundDialog dialog(objectNames);
	if (dialog.exec() != QDialog::Accepted)
		return;

	QuatT rootTransform(IDENTITY);
	const int rootIndex = dialog.GetCurrentRoot();
	if (rootIndex >= 0)
	{
		XmlNodeRef child = xmlData->getChild(rootIndex);
		child->getAttr("Pos", rootTransform.t);
		child->getAttr("Rotate", rootTransform.q);
	}

	SMannequinContexts* pContexts = CMannequinDialog::GetCurrentInstance()->Contexts();
	pContexts->backGroundObjects = xmlData;
	pContexts->backgroundRootTran = rootTransform;
}
