// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include <StdAfx.h>
#include "FacialExpressionsDialog.h"
#include <CryAnimation/ICryAnimation.h>
#include "Dialogs/QStringDialog.h"
#include "FacialExpressionUtils.h"
#include "Dialogs/QNumericBoxDialog.h"
#include "Controls/QuestionDialog.h"
#include <QDialogButtonBox>
#include "Resource.h"
#include "IUndoObject.h"
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTabWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QWheelEvent>

#define TAB_CURVES              0
#define TAB_PREVIEW             1

static const QColor kExpressionMorphTargetColor(0, 0, 160);
static const char* const kExpressionMimeType = "application/x-cryengine-facial-expression-name";
static const char* const kLegacyExpressionMimeType = "application/x-qt-windows-mime;value=\"FacialEditorExpression\"";

CExpressionsTreeCtrl::CExpressionsTreeCtrl(QWidget* pParent)
	: QTreeWidget(pParent)
	, m_pRootItem(nullptr)
	, m_pContext(nullptr)
{
	m_bIgnoreEvent = false;
	setHeaderHidden(true);
	setSelectionMode(QAbstractItemView::ExtendedSelection);
	setDragEnabled(true);
	setAcceptDrops(true);
	setDragDropMode(QAbstractItemView::DragDrop);
	setDefaultDropAction(Qt::CopyAction);
	setDropIndicatorShown(true);
	setContextMenuPolicy(Qt::CustomContextMenu);
	connect(this, &QTreeWidget::itemSelectionChanged, this, &CExpressionsTreeCtrl::OnSelectionChanged);
	connect(this, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* pItem) { OnItemExpansionChanged(pItem, true); });
	connect(this, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* pItem) { OnItemExpansionChanged(pItem, false); });
}

CExpressionsTreeCtrl::~CExpressionsTreeCtrl()
{}

//////////////////////////////////////////////////////////////////////////
void CExpressionsTreeCtrl::SetContext(CFacialEdContext* pContext)
{
	m_pContext = pContext;
	if (m_pContext)
		m_pContext->RegisterListener(this);

	HandleOrphans();
	Reload();
};

//////////////////////////////////////////////////////////////////////////
_smart_ptr<IFacialEffectorsLibrary> CExpressionsTreeCtrl::CreateLibraryOfSelectedEffectors()
{
	_smart_ptr<IFacialEffectorsLibrary> pNewLibrary = 0;
	if (m_pContext)
	{
		typedef std::map<IFacialEffector*, IFacialEffector*> EffectorCopyMap;

		class Recurser
		{
		public:
			Recurser(CExpressionsTreeCtrl* pCtrl, EffectorCopyMap& copiedEffectors, IFacialEffectorsLibrary* pCloneLibrary) :
				pCtrl(pCtrl),
				effectors(copiedEffectors),
				pCloneLibrary(pCloneLibrary)
			{
			}

			void operator()(QTreeWidgetItem* item)
			{
				RecurseToExpression(item);
			}

		private:

			IFacialEffector* RecurseToExpression(QTreeWidgetItem* item, bool forceOutputAll = false)
			{
				IFacialEffCtrl* sourceCtrl = pCtrl->GetItemCtrl(item);
				IFacialEffector* sourceEffector = 0;
				if (sourceCtrl)
					sourceEffector = sourceCtrl->GetEffector();
				if (!sourceEffector)
				{
					sourceEffector = pCloneLibrary->GetRoot();

					if (item && item->isSelected())
						forceOutputAll = true;

					for (int childIndex = 0; item && childIndex < item->childCount(); ++childIndex)
					{
						QTreeWidgetItem* child = item->child(childIndex);
						// For folders, we only copy entries if they are selected or have a child that is selected.
						if (HasSelectedChildExpression(child))
						{
							IFacialEffector* childEffector = RecurseToExpression(child, forceOutputAll);
							sourceEffector->AddSubEffector(childEffector);
						}
					}
					return 0;
				}
				else
				{
					if (sourceEffector->GetType() == EFE_TYPE_GROUP)
					{
						EffectorCopyMap::iterator itCopy = effectors.find(sourceEffector);
						if (itCopy == effectors.end())
						{
							IFacialEffector* pEffector = pCloneLibrary->CreateEffector(sourceEffector->GetType(), sourceEffector->GetName());
							itCopy = effectors.insert(std::make_pair(sourceEffector, pEffector)).first;
						}

						IFacialEffector* pEffector = (*itCopy).second;

						for (int i = 0; i < sourceEffector->GetSubEffectorCount(); ++i)
						{
							QTreeWidgetItem* child = FindItemForController(item, sourceEffector->GetSubEffCtrl(i));
							assert(child);
							if (!child)
								break;
							;

							// Check whether we have already added this expression to this folder.
							EffectorCopyMap::iterator itChildCopy = effectors.find(sourceEffector->GetSubEffector(i));
							if (itChildCopy != effectors.end())
							{
								IFacialEffector* pChildClone = (*itCopy).second;
								bool foundClone = false;
								for (int subEffectorIndex = 0; subEffectorIndex < pEffector->GetSubEffectorCount(); ++subEffectorIndex)
								{
									if (pEffector->GetSubEffector(subEffectorIndex) == pChildClone)
										foundClone = true;
								}
								if (foundClone)
									continue;
							}

							if (item->isSelected())
								forceOutputAll = true;

							// For folders, we only copy entries if they are selected or have a child that is selected.
							if (!forceOutputAll && !HasSelectedChildExpression(child))
								continue;

							IFacialEffector* childEffector = RecurseToExpression(child, forceOutputAll);
							int subEffectorIndex = pEffector->GetSubEffectorCount();
							pEffector->AddSubEffector(childEffector);

							// Probably not necessary - entries in folders shouldn't have spline information.
							IFacialEffCtrl* pCloneSubCtrl = pEffector->GetSubEffCtrl(subEffectorIndex);
							IFacialEffCtrl* pOriginalSubCtrl = sourceEffector->GetSubEffCtrl(i);
							CopyController(pCloneSubCtrl, pOriginalSubCtrl);
						}

						return (*itCopy).second;
					}
					else
					{
						EffectorCopyMap::iterator itCopy = effectors.find(sourceEffector);
						if (itCopy == effectors.end())
						{
							IFacialEffector* pEffector = pCloneLibrary->CreateEffector(sourceEffector->GetType(), sourceEffector->GetName());
							itCopy = effectors.insert(std::make_pair(sourceEffector, pEffector)).first;

							CopyExpressionParameters(pEffector, sourceEffector);

							for (int i = 0; i < sourceEffector->GetSubEffectorCount(); ++i)
							{
								QTreeWidgetItem* child = FindItemForController(item, sourceEffector->GetSubEffCtrl(i));
								assert(child);
								if (!child)
									break;
								;

								IFacialEffector* childEffector = RecurseToExpression(child);
								int subEffectorIndex = pEffector->GetSubEffectorCount();
								pEffector->AddSubEffector(childEffector);
								IFacialEffCtrl* pCloneSubCtrl = pEffector->GetSubEffCtrl(subEffectorIndex);
								IFacialEffCtrl* pOriginalSubCtrl = sourceEffector->GetSubEffCtrl(i);
								CopyController(pCloneSubCtrl, pOriginalSubCtrl);
							}
						}

						return (*itCopy).second;
					}
				}
			}

			QTreeWidgetItem* FindItemForController(QTreeWidgetItem* parent, IFacialEffCtrl* ctrl)
			{
				for (int childIndex = 0; parent && childIndex < parent->childCount(); ++childIndex)
				{
					QTreeWidgetItem* child = parent->child(childIndex);
					if (pCtrl->GetItemCtrl(child) == ctrl)
						return child;
				}

				return 0;
			}

			void CopyController(IFacialEffCtrl* pCloneSubCtrl, IFacialEffCtrl* pOriginalSubCtrl)
			{
				pCloneSubCtrl->SetFlags(pOriginalSubCtrl->GetFlags());
				pCloneSubCtrl->SetConstantBalance(pOriginalSubCtrl->GetConstantBalance());
				pCloneSubCtrl->SetConstantWeight(pOriginalSubCtrl->GetConstantWeight());

				// Copy the curve information.
				pCloneSubCtrl->SetType(pOriginalSubCtrl->GetType());
				ISplineInterpolator* pOriginalSpline = pOriginalSubCtrl->GetSpline();
				ISplineInterpolator* pCloneSpline = pCloneSubCtrl->GetSpline();
				while (pCloneSpline && pCloneSpline->GetKeyCount() > 0)
					pCloneSpline->RemoveKey(0);
				for (int key = 0; key < pOriginalSpline->GetKeyCount(); ++key)
				{
					ISplineInterpolator::ValueType value;
					pOriginalSpline->GetKeyValue(key, value);
					int cloneKeyIndex = pCloneSpline->InsertKey(FacialEditorSnapTimeToFrame(pOriginalSpline->GetKeyTime(key)), value);
					pCloneSpline->SetKeyFlags(cloneKeyIndex, pOriginalSpline->GetKeyFlags(key));
					ISplineInterpolator::ValueType tin, tout;
					pOriginalSpline->GetKeyTangents(key, tin, tout);
					pCloneSpline->SetKeyTangents(cloneKeyIndex, tin, tout);
				}
			}

			void CopyExpressionParameters(IFacialEffector* pCloneEffector, IFacialEffector* pOriginalEffector)
			{
				switch (pCloneEffector->GetType())
				{
				case EFE_TYPE_GROUP:
					break;
				case EFE_TYPE_EXPRESSION:
					break;
				case EFE_TYPE_MORPH_TARGET:
					//((CFacialMorphTarget*)pCloneEffector)->SetMorphTargetId(((CFacialMorphTarget*)pOriginalEffector)->GetMorphTargetId());
					break;
				case EFE_TYPE_BONE:
					pCloneEffector->SetParamVec3(EFE_PARAM_BONE_ROT_AXIS, pOriginalEffector->GetParamVec3(EFE_PARAM_BONE_ROT_AXIS));
					pCloneEffector->SetParamVec3(EFE_PARAM_BONE_POS_AXIS, pOriginalEffector->GetParamVec3(EFE_PARAM_BONE_POS_AXIS));
					pCloneEffector->SetParamString(EFE_PARAM_BONE_NAME, pOriginalEffector->GetParamString(EFE_PARAM_BONE_NAME));
					break;
				case EFE_TYPE_MATERIAL:
					break;
				case EFE_TYPE_ATTACHMENT:
					pCloneEffector->SetParamVec3(EFE_PARAM_BONE_ROT_AXIS, pOriginalEffector->GetParamVec3(EFE_PARAM_BONE_ROT_AXIS));
					pCloneEffector->SetParamVec3(EFE_PARAM_BONE_POS_AXIS, pOriginalEffector->GetParamVec3(EFE_PARAM_BONE_POS_AXIS));
					pCloneEffector->SetParamString(EFE_PARAM_BONE_NAME, pOriginalEffector->GetParamString(EFE_PARAM_BONE_NAME));
					break;
				default:
					assert(0);
					break;
				}
			}

			bool HasSelectedChildExpression(QTreeWidgetItem* item)
			{
				if (item && item->isSelected())
					return true;
				for (int childIndex = 0; item && childIndex < item->childCount(); ++childIndex)
				{
					QTreeWidgetItem* child = item->child(childIndex);
					if (HasSelectedChildExpression(child))
						return true;
				}
				return false;
			}

			CExpressionsTreeCtrl*    pCtrl;
			EffectorCopyMap&         effectors;
			IFacialEffectorsLibrary* pCloneLibrary;
		};

		EffectorCopyMap copiedEffectors;
		pNewLibrary = GetISystem()->GetIAnimationSystem()->GetIFacialAnimation()->CreateEffectorsLibrary();
		Recurser(this, copiedEffectors, pNewLibrary)(topLevelItem(0));
	}

	return pNewLibrary;
}

//////////////////////////////////////////////////////////////////////////
void CExpressionsTreeCtrl::Reload()
{
	const QSignalBlocker signalBlocker(this);
	setUpdatesEnabled(false);
	clear();
	m_itemsMap.clear();
	m_pRootItem = nullptr;

	if (!m_pContext || !m_pContext->pLibrary)
	{
		setUpdatesEnabled(true);
		return;
	}

	IFacialEffector* pEffector = m_pContext->pLibrary->GetRoot();
	if (pEffector)
		AddEffector(pEffector, nullptr, nullptr);

	QTreeWidgetItem* pItem = stl::find_in_map(m_itemsMap, m_pContext->pSelectedEffector, nullptr);
	if (pItem && currentItem() != pItem)
	{
		setCurrentItem(pItem);
	}

	setUpdatesEnabled(true);
}

//////////////////////////////////////////////////////////////////////////
QTreeWidgetItem* CExpressionsTreeCtrl::AddEffector(IFacialEffector* pEffector, IFacialEffCtrl* pCtrl, QTreeWidgetItem* pParent)
{
	QStyle::StandardPixmap icon = QStyle::SP_FileIcon;
	bool useMorphTargetColour = false;

	switch (pEffector->GetType())
	{
	case EFE_TYPE_GROUP:
		icon = QStyle::SP_DirIcon;
		break;
	case EFE_TYPE_MORPH_TARGET:
		useMorphTargetColour = true;
		break;
	}

	QTreeWidgetItem* pItem = new QTreeWidgetItem;
	pItem->setText(0, QString::fromUtf8(pEffector->GetName()));
	pItem->setIcon(0, style()->standardIcon(icon));
	pItem->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(reinterpret_cast<quintptr>(pCtrl)));
	if (useMorphTargetColour)
		pItem->setForeground(0, kExpressionMorphTargetColor);
	if (pParent)
		pParent->addChild(pItem);
	else
		addTopLevelItem(pItem);

	m_itemsMap[pEffector] = pItem;
	if (!pParent)
		m_pRootItem = pItem;

	int nSubCount = pEffector->GetSubEffectorCount();
	for (int i = 0; i < nSubCount; i++)
	{
		IFacialEffCtrl* pSubCtrl = pEffector->GetSubEffCtrl(i);
		//if (!(pSubCtrl->GetType() == IFacialEffCtrl::CTRL_CONSTANT && pSubCtrl->GetEffector()->GetType() == EFE_TYPE_MORPH_TARGET))

		QTreeWidgetItem* pSubItem = AddEffector(pSubCtrl->GetEffector(), pSubCtrl, pItem);
		if (pSubItem && (pSubCtrl->GetFlags() & IFacialEffCtrl::CTRL_FLAG_UI_EXPENDED))
			pSubItem->setExpanded(true);
	}
	if (pEffector->GetFlags() & EFE_FLAG_UI_EXTENDED || !pParent)
		pItem->setExpanded(true);
	pItem->sortChildren(0, Qt::AscendingOrder);
	return pItem;
}

//////////////////////////////////////////////////////////////////////////
void CExpressionsTreeCtrl::OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels)
{
	if (m_bIgnoreEvent)
		return;

	switch (event)
	{
	case EFD_EVENT_LIBRARY_UNDO:
	case EFD_EVENT_ADD:
	case EFD_EVENT_REMOVE:
		HandleOrphans();
		Reload();
		break;
	case EFD_EVENT_CHANGE:
		//Reload();
		break;
	case EFD_EVENT_SELECT_EFFECTOR:
		{
			QTreeWidgetItem* pItem = stl::find_in_map(m_itemsMap, pEffector, nullptr);
			if (pItem && currentItem() != pItem)
				setCurrentItem(pItem);
		}
		break;
	}
}

//////////////////////////////////////////////////////////////////////////
void CExpressionsTreeCtrl::HandleOrphans()
{
	IFacialEffectorsLibrary* pLibrary = (m_pContext ? m_pContext->GetLibrary() : 0);
	int orphanCount = FacialExpressionUtils::AddOrphansToGarbageFacialExpressionFolder(pLibrary);
	if (orphanCount)
	{
		string text;
		text.Format("%d orphaned expressions were found in the library.\nThese have been automatically added as children of the _garbage folder.\nTo delete them permanently, delete them from this folder.", orphanCount);
		QMessageBox::information(this, tr("Orphaned Expressions Found"), QString::fromUtf8(text.c_str()));
		if (m_pContext)
			m_pContext->bLibraryModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
IFacialEffCtrl* CExpressionsTreeCtrl::GetSelectedCtrl()
{
	return GetItemCtrl(currentItem());
}

IFacialEffCtrl* CExpressionsTreeCtrl::GetItemCtrl(const QTreeWidgetItem* pItem) const
{
	return pItem
		? reinterpret_cast<IFacialEffCtrl*>(quintptr(pItem->data(0, Qt::UserRole).toULongLong()))
		: nullptr;
}

//////////////////////////////////////////////////////////////////////////
IFacialEffector* CExpressionsTreeCtrl::GetSelectedEffector()
{
	QTreeWidgetItem* pItem = currentItem();
	if (pItem)
	{
		if (pItem == m_pRootItem)
			return m_pContext->pLibrary->GetRoot();

		IFacialEffCtrl* pCtrl = GetItemCtrl(pItem);
		if (pCtrl)
			return pCtrl->GetEffector();
	}
	return 0;
}

//////////////////////////////////////////////////////////////////////////
IFacialEffector* CExpressionsTreeCtrl::GetSelectedEffectorParent()
{
	QTreeWidgetItem* pItem = currentItem();
	if (pItem)
	{
		QTreeWidgetItem* pParent = pItem->parent();
		if (!pParent)
			return 0;
		if (pParent == m_pRootItem)
			return m_pContext->pLibrary->GetRoot();

		IFacialEffCtrl* pCtrl = GetItemCtrl(pParent);
		if (pCtrl)
			return pCtrl->GetEffector();
	}
	return 0;
}

//////////////////////////////////////////////////////////////////////////
void CExpressionsTreeCtrl::OnSelectionChanged()
{
	if (m_pContext)
	{
		QTreeWidgetItem* pItem = currentItem();
		IFacialEffCtrl* pEffCtrl = GetItemCtrl(pItem);
		IFacialEffector* pEffector = 0;

		if (pItem == m_pRootItem)
			pEffector = m_pContext->pLibrary->GetRoot();
		else if (pEffCtrl)
			pEffector = pEffCtrl->GetEffector();

		if (pEffector != m_pContext->pSelectedEffector)
		{
			m_bIgnoreEvent = true;
			m_pContext->SelectEffector(pEffector);
			m_bIgnoreEvent = false;
		}
	}
	for (QTreeWidgetItemIterator it(this); *it; ++it)
	{
		QFont font = (*it)->font(0);
		font.setBold((*it) == currentItem());
		(*it)->setFont(0, font);
	}
}

//////////////////////////////////////////////////////////////////////////
void CExpressionsTreeCtrl::OnItemExpansionChanged(QTreeWidgetItem* pItem, bool expanded)
{
	if (m_pContext)
	{
		IFacialEffCtrl* pEffCtrl = GetItemCtrl(pItem);
		if (pEffCtrl)
		{
			if (expanded)
				pEffCtrl->SetFlags(pEffCtrl->GetFlags() | IFacialEffCtrl::CTRL_FLAG_UI_EXPENDED);
			else
				pEffCtrl->SetFlags(pEffCtrl->GetFlags() & (~IFacialEffCtrl::CTRL_FLAG_UI_EXPENDED));
		}
	}
}

void CExpressionsTreeCtrl::startDrag(Qt::DropActions)
{
	IFacialEffector* pEffector = GetSelectedEffector();
	if (!pEffector)
		return;

	QByteArray expressionName(pEffector->GetName());
	auto* pMimeData = new QMimeData();
	pMimeData->setData(kExpressionMimeType, expressionName);
	expressionName.append('\0');
	pMimeData->setData(kLegacyExpressionMimeType, expressionName);
	auto* pDrag = new QDrag(this);
	pDrag->setMimeData(pMimeData);
	pDrag->exec(Qt::CopyAction, Qt::CopyAction);
}

void CExpressionsTreeCtrl::dragEnterEvent(QDragEnterEvent* pEvent)
{
	if (pEvent->mimeData()->hasFormat(kExpressionMimeType))
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

void CExpressionsTreeCtrl::dragMoveEvent(QDragMoveEvent* pEvent)
{
	QTreeWidgetItem* pItem = itemAt(pEvent->pos());
	if (pEvent->mimeData()->hasFormat(kExpressionMimeType) && GetItemCtrl(pItem))
		pEvent->acceptProposedAction();
	else
		pEvent->ignore();
}

void CExpressionsTreeCtrl::dropEvent(QDropEvent* pEvent)
{
	if (!m_pContext || !pEvent->mimeData()->hasFormat(kExpressionMimeType))
	{
		pEvent->ignore();
		return;
	}

	QTreeWidgetItem* pItem = itemAt(pEvent->pos());
	IFacialEffCtrl* pEffectorCtrl = GetItemCtrl(pItem);
	IFacialEffector* pParentEffector = pEffectorCtrl ? pEffectorCtrl->GetEffector() : nullptr;
	if (!pParentEffector)
	{
		pEvent->ignore();
		return;
	}

	const QByteArray expressionName = pEvent->mimeData()->data(kExpressionMimeType);
	const bool isToGarbageFolder = pItem->text(0) == QStringLiteral("_garbage");
	m_pContext->HandleExpressionNameDropToLibrary(pParentEffector, string(expressionName.constData()), isToGarbageFolder);
	pEvent->setDropAction(Qt::CopyAction);
	pEvent->accept();
}

//////////////////////////////////////////////////////////////////////////
// CFacialExpressionsDialog
//////////////////////////////////////////////////////////////////////////
CFacialExpressionsDialog::CFacialExpressionsDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_treeCtrl(this)
	, m_pTabWidget(new QTabWidget(this))
	, m_effectorInfoWnd(m_pTabWidget)
	, m_pContext(nullptr)
{
	m_pTabWidget->addTab(&m_effectorInfoWnd, tr("Curves"));
	m_pTabWidget->addTab(new QWidget(m_pTabWidget), tr("Preview"));

	auto* pSplitter = new QSplitter(Qt::Horizontal, this);
	pSplitter->addWidget(&m_treeCtrl);
	pSplitter->addWidget(m_pTabWidget);
	pSplitter->setStretchFactor(0, 2);
	pSplitter->setStretchFactor(1, 1);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(pSplitter);

	connect(&m_treeCtrl, &QTreeWidget::customContextMenuRequested, this, &CFacialExpressionsDialog::OnTreeRClick);
	connect(m_pTabWidget, &QTabWidget::currentChanged, this, &CFacialExpressionsDialog::OnTabSelect);
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::SetContext(CFacialEdContext* pContext)
{
	m_pContext = pContext;
	m_treeCtrl.SetContext(pContext);
	if (m_pContext)
		m_pContext->RegisterListener(this);
	m_effectorInfoWnd.SetContext(pContext);
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnTabSelect(int index)
{
	switch (index)
	{
	case TAB_CURVES:
		m_effectorInfoWnd.show();
		break;
	case TAB_PREVIEW:
		m_effectorInfoWnd.hide();
		break;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnNewFolder()
{
	if (!m_pContext)
		return;
	m_pContext->bLibraryModfied = true;

	if (m_pContext->pSelectedEffector)
	{
		QStringDialog dlg("Folder Name");
		if (dlg.exec() == QDialog::Accepted)
		{
			const string sName = dlg.GetString();
			if (m_pContext->pLibrary->Find(sName.c_str()))
			{
				CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Facial Effector with name %s already exist", sName.c_str());
				return;
			}
			IFacialEffector* pEffector = m_pContext->pLibrary->CreateEffector(EFE_TYPE_GROUP, sName.c_str());
			m_pContext->pSelectedEffector->AddSubEffector(pEffector);
			m_pContext->SendEvent(EFD_EVENT_ADD, pEffector);
			m_pContext->SetModified(pEffector);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnNewExpression(int nType)
{
	if (!m_pContext)
		return;

	if (m_pContext->pSelectedEffector)
	{
		QStringDialog dlg("Expression Name");
		if (dlg.exec() == QDialog::Accepted)
		{
			const string sName = dlg.GetString();
			IFacialEffector* pEffector = m_pContext->pLibrary->Find(sName.c_str());
			if (pEffector)
			{
				if (FacialExpressionUtils::IsExpressionInGarbage(m_pContext->pLibrary, pEffector))
				{
					string str;
					str.Format("An expression by the name of %s is in the garbage - do you want to delete it and create a new one?", sName.c_str());
					if (QDialogButtonBox::StandardButton::Yes == CQuestionDialog::SQuestion(QString(), QString::fromUtf8(str.c_str())))
					{
						m_pContext->pLibrary->RemoveEffector(pEffector);
						pEffector = 0;
					}
				}

				if (pEffector)
				{
					string str;
					str.Format("Facial Expression with name %s already exist\r\nDo you want to use the existing one?", sName.c_str());
					if (QDialogButtonBox::StandardButton::No == CQuestionDialog::SQuestion(QString(), QString::fromUtf8(str.c_str())))
					{
						return;
					}
				}
			}
			if (!pEffector)
				pEffector = m_pContext->pLibrary->CreateEffector((EFacialEffectorType)nType, sName.c_str());
			if (pEffector)
			{
				FacialExpressionUtils::RemoveFromGarbage(m_pContext->pLibrary, pEffector);
				m_pContext->pSelectedEffector->AddSubEffector(pEffector);
				m_pContext->SendEvent(EFD_EVENT_ADD, pEffector);
				m_pContext->SetModified(pEffector);
			}
			else
			{
				CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Creation of Effector %s Failed", sName.c_str());
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnRename()
{
	if (!m_pContext || !m_pContext->pSelectedEffector)
		return;

	// Root cannot be renamed.
	if (m_pContext->pSelectedEffector == m_pContext->pLibrary->GetRoot())
		return;

	if (m_pContext->pSelectedEffector->GetType() != EFE_TYPE_EXPRESSION && m_pContext->pSelectedEffector->GetType() != EFE_TYPE_GROUP && m_pContext->pSelectedEffector->GetType() != EFE_TYPE_BONE)
		return;

	QStringDialog dlg("Expression Name");
	dlg.SetString(m_pContext->pSelectedEffector->GetName());
	if (dlg.exec() == QDialog::Accepted)
	{
		const string sName = dlg.GetString();
		if (m_pContext->pLibrary->Find(sName.c_str()) != NULL)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Facial Expression with name %s already exist", sName.c_str());
			return;
		}

		CUndo undo("Rename Expression");
		m_pContext->StoreLibraryUndo();

		m_pContext->pSelectedEffector->SetName(sName.c_str());
		m_pContext->SetModified(m_pContext->pSelectedEffector);
		m_pContext->SendEvent(EFD_EVENT_CHANGE_RELOAD, m_pContext->pSelectedEffector);
		m_treeCtrl.Reload();
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnRemove()
{
	if (!m_pContext || !m_pContext->pSelectedEffector)
		return;

	// Root cannot be removed.
	if (m_pContext->pSelectedEffector == m_pContext->pLibrary->GetRoot())
		return;

	IFacialEffector* pParentEffector = m_treeCtrl.GetSelectedEffectorParent();
	if (pParentEffector && m_pContext)
	{
		CUndo undo("Remove Expression");
		m_pContext->StoreLibraryUndo();

		IFacialEffector* pEffectorToRemove = m_pContext->pSelectedEffector;
		m_pContext->SelectEffector(NULL);
		pParentEffector->RemoveSubEffector(pEffectorToRemove);
		FacialExpressionUtils::AddOrphansToGarbageFacialExpressionFolder(m_pContext->pLibrary);
		m_pContext->SetModified(pParentEffector);
		m_pContext->SendEvent(EFD_EVENT_CHANGE_RELOAD, pParentEffector);
		m_treeCtrl.Reload();
		m_pContext->SelectEffector(pParentEffector);
		m_pContext->SetModified();
		m_pContext->bLibraryModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnDelete()
{
	if (!m_pContext || !m_pContext->pSelectedEffector)
		return;

	// Root cannot be removed.
	if (m_pContext->pSelectedEffector == m_pContext->pLibrary->GetRoot())
		return;

	IFacialEffector* pParentEffector = m_treeCtrl.GetSelectedEffectorParent();
	if (m_pContext)
	{
		CUndo undo("Remove Expression");
		m_pContext->StoreLibraryUndo();

		IFacialEffector* pEffectorToRemove = m_pContext->pSelectedEffector;
		m_pContext->SelectEffector(NULL);
		m_pContext->pLibrary->RemoveEffector(pEffectorToRemove);
		FacialExpressionUtils::DeleteOrphans(m_pContext->pLibrary);
		m_pContext->SetModified(pParentEffector);
		m_pContext->SendEvent(EFD_EVENT_CHANGE_RELOAD, pParentEffector);
		m_treeCtrl.Reload();
		m_pContext->SelectEffector(pParentEffector);
		m_pContext->SetModified();
		m_pContext->bLibraryModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnEmptyGarbage()
{
	if (!m_pContext)
		return;

	CUndo undo("Empty Garbage");
	m_pContext->StoreLibraryUndo();

	m_pContext->SelectEffector(NULL);
	IFacialEffector* pGarbageFolder = FacialExpressionUtils::GetGarbageFacialExpressionFolder(m_pContext->pLibrary, false);
	if (pGarbageFolder)
	{
		pGarbageFolder->RemoveAllSubEffectors();
		m_pContext->pLibrary->RemoveEffector(pGarbageFolder);
		FacialExpressionUtils::DeleteOrphans(m_pContext->pLibrary);
		m_pContext->SetModified();
		m_pContext->SendEvent(EFD_EVENT_CHANGE_RELOAD, 0);
		m_treeCtrl.Reload();
		m_pContext->SetModified();
		m_pContext->bLibraryModfied = true;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnCopy()
{
	if (m_pContext && m_pContext->pSelectedEffector)
		m_pContext->CopyExpressionNameToClipboard(m_pContext->pSelectedEffector);
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnSetPoseFromExpression()
{
	if (m_pContext && m_pContext->pSelectedEffector)
		m_pContext->SetPoseFromExpression(m_pContext->pSelectedEffector, m_pContext->GetPreviewWeight(), m_pContext->GetSequenceTime());
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnPaste()
{
	if (m_pContext)
		m_pContext->PasteExpressionFromClipboard();
}

_smart_ptr<IFacialEffectorsLibrary> CFacialExpressionsDialog::CreateLibraryOfSelectedEffectors()
{
	return m_treeCtrl.CreateLibraryOfSelectedEffectors();
}

#define CMD_NEWFOLDER                 100
#define CMD_NEWEXPRESSION             101
#define CMD_GETFROMSLIDERS            102
#define CMD_GETFROMTIMELINE           103
#define CMD_ITEM_COPY                 106
#define CMD_ITEM_PASTE                107
#define CMD_ITEM_REMOVE               110
#define CMD_ITEM_RENAME               111
#define CMD_NEW_ATTACHMENT_CONTROLLER 112
#define CMD_NEW_BONE_CONTROLLER       113
#define CMD_ITEM_DELETE               114
#define CMD_ITEM_EMPTY_GARBAGE        115
#define CMD_SETPOSEFROMEXPRESSION     116

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnTreeRClick(const QPoint& point)
{
	if (!m_pContext)
		return;

	QTreeWidgetItem* pClickedItem = m_treeCtrl.itemAt(point);
	if (pClickedItem)
		m_treeCtrl.setCurrentItem(pClickedItem);

	// Show context menu.
	QMenu menu(this);
	auto addCommand = [&menu](const QString& text, int command)
	{
		QAction* pAction = menu.addAction(text);
		pAction->setData(command);
	};

	IFacialEffector* pSelected = m_treeCtrl.GetSelectedEffector();

	if (pSelected)
	{
		if (pSelected->GetType() == EFE_TYPE_GROUP)
			addCommand(tr("New Folder"), CMD_NEWFOLDER);
		addCommand(tr("New Expression"), CMD_NEWEXPRESSION);
		addCommand(tr("New Bone Control"), CMD_NEW_BONE_CONTROLLER);
		addCommand(tr("New Attachment Control"), CMD_NEW_ATTACHMENT_CONTROLLER);

		//menu.AppendMenu( MF_STRING,CMD_NEWEXPRESSION,"New Attachment Control" );

		menu.addSeparator();
		if (pSelected->GetType() == EFE_TYPE_EXPRESSION || pSelected->GetType() == EFE_TYPE_GROUP || pSelected->GetType() == EFE_TYPE_BONE)
		{
			addCommand(tr("Rename"), CMD_ITEM_RENAME);
		}
		if (pSelected->GetType() == EFE_TYPE_EXPRESSION)
		{
			addCommand(tr("Initialize From Sliders"), CMD_GETFROMSLIDERS);
			addCommand(tr("Initialize From Current Timeline"), CMD_GETFROMTIMELINE);
			menu.addSeparator();
			addCommand(tr("Use Expression as Pose"), CMD_SETPOSEFROMEXPRESSION);
			menu.addSeparator();
		}
		addCommand(tr("Copy"), CMD_ITEM_COPY);
		addCommand(tr("Paste"), CMD_ITEM_PASTE);

		bool isGarbageFolder = false;
		bool isInGarbageFolder = false;
		QTreeWidgetItem* pSelectedItem = m_treeCtrl.currentItem();
		if (pSelectedItem && pSelectedItem->text(0) == QStringLiteral("_garbage"))
		{
			isGarbageFolder = true;
		}
		else
		{
			for (QTreeWidgetItem* pItem = pSelectedItem; pItem; pItem = pItem->parent())
				isInGarbageFolder = isInGarbageFolder || (pItem->text(0) == QStringLiteral("_garbage"));
		}

		if (isGarbageFolder)
			addCommand(tr("Empty Garbage"), CMD_ITEM_EMPTY_GARBAGE);
		else if (isInGarbageFolder)
			addCommand(tr("Delete Permanently"), CMD_ITEM_DELETE);
		else
			addCommand(tr("Remove"), CMD_ITEM_REMOVE);
	}

	QAction* pAction = menu.exec(m_treeCtrl.viewport()->mapToGlobal(point));
	if (!pAction)
		return;
	const int cmd = pAction->data().toInt();
	switch (cmd)
	{
	case CMD_NEWFOLDER:
		OnNewFolder();
		break;
	case CMD_NEWEXPRESSION:
		OnNewExpression(EFE_TYPE_EXPRESSION);
		break;
	case CMD_NEW_ATTACHMENT_CONTROLLER:
		OnNewExpression(EFE_TYPE_ATTACHMENT);
		break;
	case CMD_NEW_BONE_CONTROLLER:
		OnNewExpression(EFE_TYPE_BONE);
		break;
	case CMD_GETFROMSLIDERS:
		{
			if (QDialogButtonBox::StandardButton::Yes == CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("This command will override all sub effectors of the selected expression")))
			{
				m_pContext->UpdateSelectedFromSliders();
				m_treeCtrl.Reload();
			}
		}
		break;
	case CMD_GETFROMTIMELINE:
		{
			if (QDialogButtonBox::StandardButton::Yes == CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("This command will override all sub effectors of the selected expression")))
			{
				QNumericBoxDialog dlg(QObject::tr("Minimum Effector Weight"), 0.1f);
				if (dlg.exec() != QDialog::Accepted)
					return;
				// minimum threshold for an effector to be included
				float minimumWeight = dlg.GetValue();
				minimumWeight = min(max(minimumWeight, -1.0f), 1.0f);

				m_pContext->UpdateSelectedFromSequenceTime(minimumWeight);
				m_treeCtrl.Reload();
			}
		}
		break;
	case CMD_SETPOSEFROMEXPRESSION:
		OnSetPoseFromExpression();
		break;
	case CMD_ITEM_COPY:
		OnCopy();
		break;
	case CMD_ITEM_PASTE:
		OnPaste();
		break;
	case CMD_ITEM_REMOVE:
		OnRemove();
		break;
	case CMD_ITEM_DELETE:
		OnDelete();
		break;
	case CMD_ITEM_EMPTY_GARBAGE:
		OnEmptyGarbage();
		break;
	case CMD_ITEM_RENAME:
		OnRename();
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels)
{
	switch (event)
	{
	case EFD_EVENT_ADD:
		break;
	case EFD_EVENT_REMOVE:
		break;
	case EFD_EVENT_CHANGE:
		break;
	case EFD_EVENT_SELECT_EFFECTOR:
		break;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFacialExpressionsDialog::wheelEvent(QWheelEvent* pEvent)
{
	CFacialEdContext::MoveToKeyDirection direction = pEvent->angleDelta().y() < 0
		? CFacialEdContext::MoveToKeyDirectionBackward
		: CFacialEdContext::MoveToKeyDirectionForward;
	if (m_pContext)
		m_pContext->MoveToFrame(direction);
	pEvent->accept();
}
