// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VehiclePartsPanel.h"

#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/IStatObj.h>
#include <CryAnimation/ICryAnimation.h>
#include "VehicleEditorDialog.h"
#include "VehicleScaleDialog.h"
#include "VehiclePartsToolsPanel.h"
#include "VehicleWheelMasterDialog.h"
#include "VehiclePrototype.h"
#include "VehicleHelperObject.h"
#include "VehiclePart.h"
#include "VehicleSeat.h"
#include "VehicleData.h"
#include "VehicleWeapon.h"
#include "VehicleComp.h"

#include <IVehicleSystem.h>

#include "IUndoObject.h"

#include <QEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>

const static bool SELECTED = true;
const static bool NOT_SELECTED = false;
const static bool UNIQUE = true;
const static bool NOT_UNIQUE = false;
const static bool EDIT_LABEL = true;
const static bool NOT_EDIT_LABEL = false;
const static bool FROM_ASSET = true;
const static bool FROM_EDITOR = false;

class CVehicleTreeWidget final : public QTreeWidget
{
public:
	explicit CVehicleTreeWidget(QWidget* pParent)
		: QTreeWidget(pParent)
	{
		setHeaderHidden(true);
		setSelectionMode(QAbstractItemView::SingleSelection);
		setEditTriggers(QAbstractItemView::NoEditTriggers);
		setContextMenuPolicy(Qt::CustomContextMenu);
	}

	VehicleTreeItem InsertItem(const char* name, int, int, VehicleTreeItem parent)
	{
		auto* item = new QTreeWidgetItem(QStringList(QString::fromUtf8(name)));
		item->setFlags(item->flags() | Qt::ItemIsEditable);
		if (parent)
			parent->addChild(item);
		else
			addTopLevelItem(item);
		return item;
	}

	void SetItemData(VehicleTreeItem item, quintptr data) { if (item) item->setData(0, Qt::UserRole, QVariant::fromValue(data)); }
	quintptr GetItemData(VehicleTreeItem item) const { return item ? item->data(0, Qt::UserRole).value<quintptr>() : 0; }
	void Expand(VehicleTreeItem item, int) { if (item) item->setExpanded(true); }
	void SelectItem(VehicleTreeItem item) { setCurrentItem(item); }
	VehicleTreeItem GetSelectedItem() const { return currentItem(); }
	void EditLabel(VehicleTreeItem item) { if (item) editItem(item, 0); }
	VehicleTreeItem GetParentItem(VehicleTreeItem item) const { return item ? item->parent() : nullptr; }
	void DeleteAllItems() { clear(); }
	void DeleteItem(VehicleTreeItem item)
	{
		if (!item)
		{
			clear();
			return;
		}
		if (auto* parent = item->parent())
			delete parent->takeChild(parent->indexOfChild(item));
		else
			delete takeTopLevelItem(indexOfTopLevelItem(item));
	}
	void SetItemText(VehicleTreeItem item, const char* text) { if (item) item->setText(0, QString::fromUtf8(text)); }
	void SortChildren(VehicleTreeItem item)
	{
		if (item)
			item->sortChildren(0, Qt::AscendingOrder);
		else
			sortItems(0, Qt::AscendingOrder);
	}
};

CVehiclePartsPanel::CVehiclePartsPanel(CVehicleEditorDialog* pDialog, QWidget* pParent)
	: QWidget(pParent)
	, m_pVehicle(nullptr)
	, m_pSelItem(0)
	, m_partToTree(pDialog->m_partToTree)
	, m_pPropsCtrl(nullptr)
	, m_pTreeCtrl(new CVehicleTreeWidget(this))
	, m_hVehicle(nullptr)
	, m_pHorizontalSplitter(new QSplitter(Qt::Horizontal, this))
	, m_pVerticalSplitter(new QSplitter(Qt::Vertical, m_pHorizontalSplitter))
	, m_pToolsPanel(new CPartsToolsPanel(this, m_pVerticalSplitter))
{
	assert(pDialog); // dialog is needed
	m_pDialog = pDialog;

	m_pObjMan = GetIEditor()->GetObjectManager();
	m_pMainPart = 0;
	m_pRootVar = 0;
	m_classBlock.AddRef(); // don't release
	m_bSeats = true;

	m_pPropsCtrl = new CPropertyCtrlExt(m_pVerticalSplitter);
	m_pPropsCtrl->SetSelectionCallback([this](IVariable* pVariable) { m_pDialog->OnPropsSelChanged(pVariable); });
	m_pHorizontalSplitter->addWidget(m_pTreeCtrl);
	m_pHorizontalSplitter->addWidget(m_pVerticalSplitter);
	m_pVerticalSplitter->addWidget(m_pToolsPanel);
	m_pVerticalSplitter->addWidget(m_pPropsCtrl);
	m_pHorizontalSplitter->setSizes({ 250, 150 });
	m_pVerticalSplitter->setSizes({ 180, 200 });

	auto* layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(m_pHorizontalSplitter);

	m_pTreeCtrl->viewport()->installEventFilter(this);
	connect(m_pTreeCtrl, &QTreeWidget::currentItemChanged, this,
		[this](QTreeWidgetItem* current, QTreeWidgetItem*) { OnSelect(current); });
	connect(m_pTreeCtrl, &QTreeWidget::itemDoubleClicked, this,
		[this](QTreeWidgetItem* item, int) { m_pTreeCtrl->EditLabel(item); });
	connect(m_pTreeCtrl, &QTreeWidget::itemChanged, this,
		[this](QTreeWidgetItem* item, int) { OnHelperRenameDone(item); });
	connect(m_pTreeCtrl, &QWidget::customContextMenuRequested, this,
		[this](const QPoint& point) { OnItemRClick(point); });
}

CVehiclePartsPanel::~CVehiclePartsPanel() = default;

//////////////////////////////////////////////////////////////////////////
bool CVehiclePartsPanel::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject == m_pTreeCtrl->viewport() && pEvent->type() == QEvent::KeyPress)
	{
		auto* keyEvent = static_cast<QKeyEvent*>(pEvent);
		if (keyEvent->key() == Qt::Key_Delete)
		{
			OnDeleteItem();
			return true;
		}
		if (keyEvent->key() == Qt::Key_F2)
		{
			OnHelperRename();
			return true;
		}
	}
	return QWidget::eventFilter(pObject, pEvent);
}

//////////////////////////////////////////////////////////////////////////////
// called when selection in tree control changes
void CVehiclePartsPanel::OnSelect(VehicleTreeItem item)
{
	if (!item)
	{
		return;
	}

	m_pPropsCtrl->Clear();
	m_pPropsCtrl->SetUpdateCallback([this](IVariable* pVariable) { OnApplyChanges(pVariable); });

	CBaseObject* pObj = reinterpret_cast<CBaseObject*>(m_pTreeCtrl->GetItemData(item));

	if (!pObj || dynamic_cast<const CVehiclePrototype*>(pObj))
	{
		return;
	}

	IVeedObject* pVO = IVeedObject::GetVeedObject(pObj);

	// open properties of this obj
	IVariable* pVar = pVO->GetVariable();

	if (pVar)
	{
		CVarBlockPtr block = new CVarBlock();
		block->AddVariable(pVar);
		m_pPropsCtrl->SetVarBlock(block);
		m_pPropsCtrl->expandAll();

		for (int i = 0; i < pVar->GetNumVariables(); ++i)
		{
			IVariable* pSubVar = pVar->GetVariable(i);
			m_pDialog->OnPropsSelChanged(pSubVar);
		}

		// if its a Part, also expand SubVariable
		if (dynamic_cast<const CVehiclePart*>(pObj))
		{
			if (IVariable* pSubVar = GetChildVar(pVar, ((CVehiclePart*)pObj)->GetPartClass()))
				m_pPropsCtrl->SetVariableExpanded(pSubVar, true);

			pVO->OnTreeSelection();
		}
	}

	if (!pObj->IsSelected())
		GetIEditor()->GetObjectManager()->SelectObject(pObj);
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnItemRClick(const QPoint& point)
{
	if (!m_pVehicle)
		return;

	VehicleTreeItem hItem = m_pTreeCtrl->itemAt(point);

	if (hItem)
	{
		m_pTreeCtrl->SelectItem(hItem);
		CBaseObject* pObj = reinterpret_cast<CBaseObject*>(m_pTreeCtrl->GetItemData(hItem));

		if (!pObj)
			return;

		m_pSelItem = pObj;
		QMenu menu(this);
		auto addAction = [&menu](const QString& text, auto callback)
		{
			QObject::connect(menu.addAction(text), &QAction::triggered, callback);
		};

		if (dynamic_cast<const CVehiclePrototype*>(pObj))
		{
			addAction(tr("Add Part"), [this]() { OnPartNew(); });
			addAction(tr("Add Seat"), [this]() { OnSeatNew(); });
			addAction(tr("Add Component"), [this]() { OnComponentNew(); });
			addAction(tr("Add Helper"), [this]() { OnHelperNew(); });
			menu.addSeparator();
			addAction(tr("Update Scale"), [this]() { OnScaleHelpers(); });
		}
		else if (dynamic_cast<const CVehiclePart*>(pObj))
		{
			addAction(tr("Rename"), [this]() { OnHelperRename(); });
			addAction(tr("Delete"), [this]() { OnDeleteItem(); });

			CVehiclePart* pPart = (CVehiclePart*)pObj;

			if (!pPart->IsLeaf())
			{
				menu.addSeparator();
				addAction(tr("Add Part"), [this]() { OnPartNew(); });
				addAction(tr("Add Seat"), [this]() { OnSeatNew(); });
			}
			else if (pPart->GetPartClass() == PARTCLASS_WHEEL)
			{
				menu.addSeparator();
				addAction(tr("Edit Wheel Master"), [this]() { OnEditWheelMaster(); });
			}
		}
		else if (dynamic_cast<const CVehicleSeat*>(pObj))
		{
			addAction(tr("Rename"), [this]() { OnHelperRename(); });
			addAction(tr("Delete"), [this]() { OnDeleteItem(); });
			menu.addSeparator();
			addAction(tr("Add Primary Weapon"), [this]() { OnPrimaryWeaponNew(); });
		}
		else if (dynamic_cast<const CVehicleHelper*>(pObj))
		{
			if (!((CVehicleHelper*)pObj)->IsFromGeometry())
			{
				addAction(tr("Rename"), [this]() { OnHelperRename(); });
				addAction(tr("Delete"), [this]() { OnDeleteItem(); });
			}
		}
		else if (dynamic_cast<const CVehicleComponent*>(pObj))
		{
			addAction(tr("Rename"), [this]() { OnHelperRename(); });
			addAction(tr("Delete"), [this]() { OnDeleteItem(); });
		}
		else
			CryLog("unknown item clicked");

		menu.exec(m_pTreeCtrl->viewport()->mapToGlobal(point));
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnPartSelect()
{
	VehicleTreeItem hSelItem = m_pTreeCtrl->GetSelectedItem();
	CBaseObject* pSelPart = (CBaseObject*)m_pTreeCtrl->GetItemData(hSelItem);

	if (pSelPart)
	{
		GetIEditor()->GetObjectManager()->SelectObject(pSelPart);
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnPartNew()
{
	CScopedSuspendUndo susp;
	assert(m_pSelItem);

	// part creation

	VehicleTreeItem hSelItem = m_pTreeCtrl->GetSelectedItem();
	CBaseObject* pParent = (CBaseObject*)m_pTreeCtrl->GetItemData(hSelItem);

	// create obj
	CVehiclePart* pObj = (CVehiclePart*)GetIEditor()->GetObjectManager()->NewObject("VehiclePart");

	if (pObj)
	{
		//pObj->SetHidden(true);
		pObj->SetName("NewPart");
		pObj->SetWorldTM(m_pVehicle->GetWorldTM());
		pObj->SetVehicle(m_pVehicle);
		pObj->UpdateObjectFromVar();

		if (pParent)
		{
			if (pParent == m_pVehicle)
			{
				((CVehiclePrototype*)pParent)->AddPart(pObj);
			}
			else if (dynamic_cast<const CVehiclePart*>(pParent))
			{
				((CVehiclePart*)pParent)->AddPart(pObj);
			}

			VehicleTreeItem hItem = InsertTreeItem(pObj, hSelItem, true);
			m_pTreeCtrl->EditLabel(hItem);
		}

		pObj->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);

		GetIEditor()->SetModifiedFlag();
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnComponentNew()
{
	CScopedSuspendUndo susp;
	assert(m_pSelItem);

	VehicleTreeItem hSelItem = m_pTreeCtrl->GetSelectedItem();
	CVehiclePrototype* pParent = (CVehiclePrototype*)m_pTreeCtrl->GetItemData(hSelItem);

	// create obj
	CVehicleComponent* pComp = (CVehicleComponent*)GetIEditor()->GetObjectManager()->NewObject("VehicleComponent");

	if (pComp)
	{
		pComp->SetVehicle(m_pVehicle);
		pComp->CreateVariable();

		if (pParent)
		{
			pParent->AddComponent(pComp);
			pComp->ResetPosition();

			VehicleTreeItem hItem = InsertTreeItem(pComp, hSelItem, true);
			m_pTreeCtrl->EditLabel(hItem);
		}

		pComp->UpdateObjectFromVar();

		pComp->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);

		GetIEditor()->SetModifiedFlag();
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnSeatNew()
{
	CScopedSuspendUndo susp;
	assert(m_pSelItem);

	VehicleTreeItem hSelItem = m_pTreeCtrl->GetSelectedItem();
	CBaseObject* pParent = (CBaseObject*)m_pTreeCtrl->GetItemData(hSelItem);

	// create obj
	CVehicleSeat* pSeat = (CVehicleSeat*)GetIEditor()->GetObjectManager()->NewObject("VehicleSeat");

	if (pSeat)
	{
		pSeat->SetHidden(true);
		pSeat->SetVehicle(m_pVehicle);
		pSeat->UpdateObjectFromVar();

		if (pParent)
		{
			pParent->AttachChild(pSeat);
			pSeat->UpdateVarFromObject();

			VehicleTreeItem hItem = InsertTreeItem(pSeat, hSelItem, true);
			m_pTreeCtrl->EditLabel(hItem);
		}

		pSeat->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);

		GetIEditor()->SetModifiedFlag();
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnPrimaryWeaponNew()
{
	CVehicleSeat* pSeat = (CVehicleSeat*)m_pTreeCtrl->GetItemData(m_pTreeCtrl->GetSelectedItem());

	if (pSeat)
	{
		CreateWeapon(WEAPON_PRIMARY, pSeat);
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnSecondaryWeaponNew()
{
	CVehicleSeat* pSeat = (CVehicleSeat*)m_pTreeCtrl->GetItemData(m_pTreeCtrl->GetSelectedItem());

	if (pSeat)
	{
		CreateWeapon(WEAPON_SECONDARY, pSeat);
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnHelperNew()
{
	CScopedSuspendUndo susp;
	assert(m_pSelItem);

	// helper creation:
	// - create Helper object in editor
	// - create tree item

	// place helper above vehicle
	AABB bbox;
	m_pVehicle->GetBoundBox(bbox);
	Vec3 pos = m_pVehicle->GetWorldTM().GetTranslation() + Vec3(0, 0, bbox.GetSize().z + 0.25f);

	// create obj
	CreateHelperObject(pos, Vec3(FORWARD_DIRECTION), "NewHelper", UNIQUE, SELECTED, EDIT_LABEL, FROM_EDITOR);

	GetIEditor()->SetModifiedFlag();
}

//////////////////////////////////////////////////////////////////////////////
VehicleTreeItem CVehiclePartsPanel::InsertTreeItem(CBaseObject* pObj, CBaseObject* pParent, bool select /*=false*/)
{
	VehicleTreeItem hParentItem = (stl::find_in_map(m_partToTree, pParent, STreeItem())).item;

	if (hParentItem)
	{
		return InsertTreeItem(pObj, hParentItem, select);
	}

	return 0;
}

//////////////////////////////////////////////////////////////////////////////
VehicleTreeItem CVehiclePartsPanel::InsertTreeItem(CBaseObject* pObj, VehicleTreeItem hParent, bool select /*=false*/)
{
	IVeedObject* pVO = IVeedObject::GetVeedObject(pObj);

	if (!pVO)
	{
		return NULL;
	}

	int icon = pVO->GetIconIndex();
	VehicleTreeItem hItem = m_pTreeCtrl->InsertItem(pObj->GetName(), icon, icon, hParent);

	m_pTreeCtrl->SetItemData(hItem, (quintptr)pObj);
	m_pTreeCtrl->Expand(hParent, 0);

	if (select)
	{
		m_pTreeCtrl->SelectItem(hItem);
		m_pSelItem = pObj;
	}

	//m_pTreeCtrl->EditLabel(hItem);

	m_partToTree[pObj] = STreeItem(hItem, hParent);

	return hItem;
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnDeleteItem()
{
	CScopedSuspendUndo susp;

	VehicleTreeItem hItem = m_pTreeCtrl->GetSelectedItem();

	if (!hItem)
	{
		return;
	}

	CBaseObject* pObj = (CBaseObject*)m_pTreeCtrl->GetItemData(hItem);

	if (pObj == m_pVehicle) // don't delete vehicle itself
	{
		return;
	}

	DeleteObject(pObj);
	DeleteTreeItem(m_partToTree.find(pObj));

	m_pSelItem = 0;
}

//////////////////////////////////////////////////////////////////////////////
CVehiclePart* CVehiclePartsPanel::GetPartForHelper(CVehicleHelper* pHelper)
{
	TPartToTreeMap::iterator it = m_partToTree.find((CBaseObject*)pHelper);

	if (it != m_partToTree.end())
	{
		VehicleTreeItem hParent = m_pTreeCtrl->GetParentItem(it->second.item);
		CVehiclePart* pPart = (CVehiclePart*)m_pTreeCtrl->GetItemData(hParent);
		return pPart;
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::DeleteObject(CBaseObject* pObj)
{
	CScopedSuspendUndo susp;
	// delete editor object
	pObj->signalChanged.DisconnectObject(this);
	GetIEditor()->DeleteObject(pObj);
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnHelperRename()
{
	if (VehicleTreeItem item = m_pTreeCtrl->GetSelectedItem())
		m_pTreeCtrl->EditLabel(item);
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnHelperRenameDone(VehicleTreeItem item)
{
	if (!item)
		return;

	CBaseObject* pObj = reinterpret_cast<CBaseObject*>(m_pTreeCtrl->GetItemData(item));
	if (!pObj)
		return;

	const QByteArray newName = item->text(0).toUtf8();
	if (strcmp(newName.constData(), pObj->GetName()) == 0)
		return;

	CScopedSuspendUndo susp;
	pObj->SetName(newName.constData());
	if (IVeedObject* pVO = IVeedObject::GetVeedObject(pObj))
		pVO->UpdateVarFromObject();

}

//////////////////////////////////////////////////////////////////////////////
IVariable* CVehiclePartsPanel::GetVariable()
{
	return m_pRootVar;
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::UpdateVehiclePrototype(CVehiclePrototype* pProt)
{
	CScopedSuspendUndo susp;

	// delete parts of current vehicle, if present
	m_pDialog->DeleteEditorObjects();

	assert(pProt && pProt->GetVariable());
	m_pVehicle = pProt;
	m_pRootVar = pProt->GetVehicleData()->GetRoot()->Clone(true);

	if (m_pPropsCtrl)
		m_pPropsCtrl->SetVehicleVar(m_pRootVar);

	ReloadTreeCtrl();

	ShowAssetHelpers(m_pToolsPanel->ShowsAssetHelpers());

	m_pVehicle->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);

	GetIEditor()->SetModifiedFlag();

#ifdef _DEBUG
	DumpPartTreeMap();
#endif
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ReloadTreeCtrl()
{
	if (m_pVehicle)
	{
		m_pTreeCtrl->DeleteAllItems();

		int icon = IVeedObject::GetVeedObject(m_pVehicle)->GetIconIndex();
		m_hVehicle = m_pTreeCtrl->InsertItem(m_pVehicle->GetCEntity()->GetEntityClass(), icon, icon, nullptr);
		m_pTreeCtrl->SetItemData(m_hVehicle, (quintptr)m_pVehicle);
		m_pTreeCtrl->Expand(m_hVehicle, 0);

		FillParts(GetVariable());   // parse parts in vehicle xml
		FillHelpers(GetVariable()); // add all helpers
		FillAssetHelpers();
		FillComps(GetVariable()); // add components
		FillSeats();              // add seats to tree
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnApplyChanges(IVariable* pVar)
{
	bool bReloadTree = false;

	if (pVar)
	{
		if (stricmp(pVar->GetName(), "name") == 0)
		{
			VehicleTreeItem hItem = m_pTreeCtrl->GetSelectedItem();
			assert(hItem);

			m_pTreeCtrl->SetItemText(hItem, pVar->GetDisplayValue().c_str());
		}
		else if (stricmp(pVar->GetName(), "part") == 0)
		{
			bReloadTree = true;
		}
	}

	UpdateVariables();

	if (bReloadTree)
	{
		ReloadTreeCtrl();
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::UpdateVariables()
{
	// push workspace data into main tree
	ReplaceChildVars(m_pRootVar, m_pVehicle->GetVariable());
}

//////////////////////////////////////////////////////////////////////////////
CVehicleHelper* CVehiclePartsPanel::CreateHelperObject(const Vec3& pos, const Vec3& dir, const string& name, bool unique, bool select, bool editLabel, bool isFromAsset, IVariable* pHelperVar /*=0*/)
{
	CScopedSuspendUndo susp;

	if (name.empty()) // don't allow to create nameless helpers
	{
		return 0;
	}

	static IObjectManager* pObjMan = GetIEditor()->GetObjectManager();
	CVehicleHelper* pObj = (CVehicleHelper*)pObjMan->NewObject("VehicleHelper");

	if (pObj && dynamic_cast<const CVehicleHelper*>(pObj))
	{
		pObj->SetHidden(false);

		if (unique)
		{
			pObj->SetUniqName(name.c_str());
		}
		else
		{
			pObj->SetName(name.c_str());
		}

		if (select)
		{
			//GetIEditor()->ClearSelection();
			//GetIEditor()->SelectObject(pObj);
		}

		Vec3 direction = (dir.GetLengthSquared() > 0) ? dir.GetNormalized() : Vec3(0, 1, 0);
		Matrix34 tm = Matrix33::CreateRotationVDir(m_pVehicle->GetWorldTM().TransformVector(direction));

		pObj->SetIsFromGeometry(isFromAsset);

		tm.SetTranslation(pos);
		pObj->SetWorldTM(tm);

		VehicleTreeItem hItem = InsertTreeItem(pObj, m_hVehicle, select);

		if (editLabel)
		{
			m_pTreeCtrl->EditLabel(hItem);
		}

		m_pVehicle->AddHelper(pObj, pHelperVar);

		pObj->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);

		return pObj;
	}

	if (pObj)
	{
		delete pObj;
	}

	return 0;
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::CreateHelpersFromStatObj(IStatObj* pObj, CVehiclePart* pParent)
{
	CScopedSuspendUndo susp;

	if (!pObj)
	{
		return;
	}

	// parse all subobjects, check if helper, and create
	for (int j = 0; j < pObj->GetSubObjectCount(); ++j)
	{
		IStatObj::SSubObject* pSubObj = pObj->GetSubObject(j);

		//CryLog("sub <%s> type %i", pSubObj->name, pSubObj->nType);
		if (pSubObj->nType == STATIC_SUB_OBJECT_DUMMY)
		{
			// check if there's already a helper with that name on this part -> skip
			if (m_pVehicle->GetHelper(pSubObj->name))
			{
				//CryLog("helper %s already loaded from xml, skipping", pSubObj->name);
				continue;
			}

			Vec3 vPos = pObj->GetHelperPos(pSubObj->name);

			if (vPos.IsZero())
			{
				continue;
			}

			vPos = m_pVehicle->GetCEntity()->GetIEntity()->GetWorldTM().TransformPoint(vPos);
			string name(pSubObj->name);
			CreateHelperObject(vPos, Vec3(FORWARD_DIRECTION), name, NOT_UNIQUE, NOT_SELECTED, NOT_EDIT_LABEL, FROM_ASSET);
		}
	}

	GetIEditor()->SetModifiedFlag();
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ShowObject(TPartToTreeMap::iterator it, bool bShow)
{
	// hide/show object and remove/insert tree item
	CBaseObject* pObj = it->first;
	pObj->SetHidden(!bShow);

	if (!bShow)
	{
		// delete item from tree and set to 0 in map
		m_pTreeCtrl->DeleteItem(it->second.item);
		it->second.item = 0;
	}
	else if (it->second.item == 0)
	{
		// if currently hidden, insert beneath parent item
		int icon = IVeedObject::GetVeedObject(pObj)->GetIconIndex();
		it->second.item = m_pTreeCtrl->InsertItem(pObj->GetName(), icon, icon, it->second.parent);
		m_pTreeCtrl->SetItemData(it->second.item, (quintptr)pObj);

		if (!it->second.item)
		{
			CryLog("InsertItem for %s failed!", pObj->GetName());
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ShowVeedHelpers(bool bShow)
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		if (dynamic_cast<const CVehicleHelper*>((*it).first))
		{
			CVehicleHelper* pHelper = (CVehicleHelper*)it->first;

			if (!pHelper->IsFromGeometry())
			{
				ShowObject(it, bShow);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ShowSeats(bool bShow)
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		if (dynamic_cast<const CVehicleSeat*>((*it).first))
		{
			ShowObject(it, bShow);
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ShowComps(bool bShow)
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		if (dynamic_cast<const CVehicleComponent*>((*it).first))
		{
			ShowObject(it, bShow);
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ShowWheels(bool bShow)
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		if (dynamic_cast<const CVehiclePart*>((*it).first))
		{
			CVehiclePart* pPart = (CVehiclePart*)it->first;

			if (pPart->GetPartClass() == PARTCLASS_WHEEL)
			{
				ShowObject(it, bShow);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ShowAssetHelpers(bool bShow)
{
	CScopedSuspendUndo susp;

	if (bShow)
	{
		// TODO: Automatically recreating list asset helpers when vehicle geometry changes.
		// Need callback when an animated part is created.
		// Currently will need to check/uncheck the box for the update to happen.
		RemoveAssetHelpers();
		FillAssetHelpers();
	}
	else
	{
		HideAssetHelpers();
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::DeleteTreeItem(TPartToTreeMap::iterator it)
{
	// delete tree item, erase from map
	m_pTreeCtrl->DeleteItem((*it).second.item);
	m_partToTree.erase(it);
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::FillAssetHelpers()
{
	CScopedSuspendUndo susp;

	if (m_pVehicle == NULL)
	{
		return;
	}

	IEntity* pEntity = m_pVehicle->GetCEntity()->GetIEntity();

	IVehicleSystem* pVehicleSystem = NULL;

	if (gEnv->pGameFramework)
	{
		pVehicleSystem = gEnv->pGameFramework->GetIVehicleSystem();
	}

	if (pVehicleSystem == NULL)
	{
		return;
	}

	IVehicle* pVehicle = pVehicleSystem->GetVehicle(pEntity->GetId());
	assert(pVehicle != NULL);

	if (pVehicle == NULL)
	{
		return;
	}

	for (int partIndex = 0; partIndex < pVehicle->GetPartCount(); partIndex++)
	{
		IVehiclePart* pPart = pVehicle->GetPart(partIndex);

		const TVehicleObjectId ANIMATED_PART_ID = pVehicleSystem->GetVehicleObjectId("Animated");
		TVehicleObjectId partId = pPart->GetId();
		bool isAnimatedPart = (partId == ANIMATED_PART_ID);

		if (isAnimatedPart)
		{
			IEntity* pPartEntity = pPart->GetEntity();

			if (pPartEntity != NULL)
			{
				int slot = pPart->GetSlot();
				ICharacterInstance* pCharacter = pPartEntity->GetCharacter(slot);

				if (pCharacter != NULL)
				{
					ISkeletonPose* pSkeletonPose = pCharacter->GetISkeletonPose();
					IDefaultSkeleton& rIDefaultSkeleton = pCharacter->GetIDefaultSkeleton();
					assert(pSkeletonPose != NULL);

					int32 numJoints = rIDefaultSkeleton.GetJointCount();

					for (int32 jointId = 0; jointId < numJoints; jointId++)
					{
						string jointName = rIDefaultSkeleton.GetJointNameByID(jointId);

						const QuatT& joint = pSkeletonPose->GetRelJointByID(jointId);

						const Vec3& localPosition = joint.t;
						const Vec3 position = m_pVehicle->GetWorldTM().TransformPoint(localPosition);

						const Vec3& direction = joint.GetColumn1();

						CVehicleHelper* pHelper = CreateHelperObject(position, direction, jointName, NOT_UNIQUE, NOT_SELECTED, NOT_EDIT_LABEL, FROM_ASSET);
						pHelper->UpdateVarFromObject();
					}
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::RemoveAssetHelpers()
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); )
	{
		bool found = false;

		if (dynamic_cast<const CVehicleHelper*>((*it).first))
		{
			CVehicleHelper* pHelper = (CVehicleHelper*)(it->first);

			if (pHelper->IsFromGeometry())
			{
				DeleteObject(pHelper);
				DeleteTreeItem(it++);
				found = true;
			}
		}

		if (!found)
		{
			++it;
		}
	}

	GetIEditor()->SetModifiedFlag();
}

void CVehiclePartsPanel::HideAssetHelpers()
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); )
	{
		bool found = false;

		if (dynamic_cast<const CVehicleHelper*>((*it).first))
		{
			CVehicleHelper* pHelper = (CVehicleHelper*)(it->first);

			if (pHelper->IsFromGeometry())
			{
				DeleteTreeItem(it++);
				pHelper->SetHidden(true);
				found = true;
			}
		}

		if (!found)
		{
			++it;
		}
	}

	GetIEditor()->SetModifiedFlag();
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::FillSeats()
{
	CScopedSuspendUndo susp;
	// get seats, create objs, add to treeview

	IVariable* pData = GetVariable();
	IVariable* pSeatsVar = GetChildVar(pData, "Seats", false);

	if (pSeatsVar)
	{
		for (int i = 0; i < pSeatsVar->GetNumVariables(); ++i)
		{
			IVariable* pSeatVar = pSeatsVar->GetVariable(i);

			// adds missing child vars
			CVehicleData::FillDefaults(pSeatVar, "Seat", GetChildVar(CVehicleData::GetDefaultVar(), "Seats"));

			// create new seat object
			CVehicleSeat* pSeatObj = (CVehicleSeat*)GetIEditor()->GetObjectManager()->NewObject("VehicleSeat");

			if (!pSeatObj)
			{
				continue;
			}

			pSeatObj->SetHidden(true);
			pSeatObj->SetVehicle(m_pVehicle);
			pSeatObj->SetVariable(pSeatVar);

			VehicleTreeItem hParentItem;

			// attach to vehicle or parent part, if present
			bool bPart = false;

			if (IVariable* pPartVar = GetChildVar(pSeatVar, "part"))
			{
				string sPart;
				pPartVar->Get(sPart);
				CVehiclePart* pPartObj = FindPart(sPart);

				if (pPartObj)
				{
					VeedLog("Attaching Seat to part %s", sPart.c_str());
					pPartObj->AttachChild(pSeatObj);
					hParentItem = (stl::find_in_map(m_partToTree, pPartObj, STreeItem())).item;
					bPart = true;
				}
			}

			if (!bPart)
			{
				// fallback
				VeedLog("no part found for seat, attaching to vehicle");
				m_pVehicle->AttachChild(pSeatObj);
				hParentItem = m_hVehicle;
			}

			InsertTreeItem(pSeatObj, hParentItem);
			pSeatObj->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);

			// create weapon objects
			if (IVariable* pWeapons = GetChildVar(pSeatVar, "Weapons", true))
			{
				if (IVariable* pPrim = GetChildVar(pWeapons, "Primary"))
					for (int i = 0; i < pPrim->GetNumVariables(); ++i)
					{
						CreateWeapon(WEAPON_PRIMARY, pSeatObj, pPrim->GetVariable(i));
					}

				if (IVariable* pSec = GetChildVar(pWeapons, "Secondary"))
					for (int i = 0; i < pSec->GetNumVariables(); ++i)
					{
						CreateWeapon(WEAPON_SECONDARY, pSeatObj, pSec->GetVariable(i));
					}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
CVehicleWeapon* CVehiclePartsPanel::CreateWeapon(int weaponType, CVehicleSeat* pSeat, IVariable* pVar /*=0*/)
{
	CScopedSuspendUndo susp;

	IObjectManager* pObjMan = GetIEditor()->GetObjectManager();
	CVehicleWeapon* pObj = (CVehicleWeapon*)pObjMan->NewObject("VehicleWeapon");

	if (pObj)
	{
		pSeat->AddWeapon(weaponType, pObj, pVar);
		pObj->SetHidden(true);

		InsertTreeItem(pObj, pSeat);

		ReloadPropsCtrl();

		pObj->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);
		return pObj;
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::DeleteSeats()
{
	DeleteTreeObjects(MakeObjectTypeQuery<CVehicleSeat>());
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::DumpPartTreeMap()
{
	int i = 0;
	VeedLog("PartToTreeMap is:");

	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		VeedLog("[%i] %s", i++, (*it).first->GetName());
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::DeleteTreeObjects(const SObjectTypeQuery& typeQuery)
{
	CScopedSuspendUndo susp;

#ifdef _DEBUG
	DumpPartTreeMap();
#endif

	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); )
	{
		if (typeQuery.Matches((*it).first))
		{
			// delete tree item, delete editor object, erase from map
			m_pTreeCtrl->DeleteItem((*it).second.item);
			(*it).first->signalChanged.DisconnectObject(this);
			m_pObjMan->DeleteObject(it->first);
			m_partToTree.erase(it++);
		}
		else
		{
			++it;
		}
	}

	GetIEditor()->SetModifiedFlag();
}

//////////////////////////////////////////////////////////////////////////////
CVehiclePart* CVehiclePartsPanel::FindPart(const string& name)
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		CBaseObject* pObj = (*it).first;

		if (dynamic_cast<const CVehiclePart*>(pObj) && pObj->GetName() == name)
		{
			return (CVehiclePart*)pObj;
		}
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////////////
CVehiclePart* CVehiclePartsPanel::GetMainPart()
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		if (dynamic_cast<const CVehiclePart*>((*it).first) && ((CVehiclePart*)it->first)->IsMainPart())
		{
			return (CVehiclePart*)it->first;
		}
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::FillComps(IVariablePtr pData)
{
	if (!m_pVehicle)
	{
		return;
	}

	CScopedSuspendUndo susp;

	VehicleTreeItem hRoot = m_hVehicle;

	IVariable* pComps = GetChildVar(pData, "Components");

	if (pComps)
	{
		int numChildren = pComps->GetNumVariables();

		for (int i = 0; i < numChildren; ++i)
		{
			IVariable* pVar = pComps->GetVariable(i);

			// adds missing child vars
			CVehicleData::FillDefaults(pVar, "Component", GetChildVar(CVehicleData::GetDefaultVar(), "Components"));

			// create new comp object
			CVehicleComponent* pComp = (CVehicleComponent*)GetIEditor()->GetObjectManager()->NewObject("VehicleComponent");

			if (!pComp)
			{
				continue;
			}

			pComp->SetVehicle(m_pVehicle);

			m_pVehicle->AttachChild(pComp);
			pComp->SetVariable(pVar);

			InsertTreeItem(pComp, hRoot);
			pComp->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);
		}
	}

	ShowComps(m_pToolsPanel->ShowsComponents());

}

//////////////////////////////////////////////////////////////////////////////
int CVehiclePartsPanel::FillParts(IVariablePtr pData)
{
	CScopedSuspendUndo susp;

	if (!m_pVehicle)
	{
		return 0;
	}

	VehicleTreeItem hRoot = m_hVehicle;

	IVariable* pParts = GetChildVar(pData, "Parts", false);

	if (pParts && pParts->GetNumVariables() > 0)
	{
		if (IVariable* pFirstPart = pParts->GetVariable(0))
		{
			// mark first part as main
			IVariable* pVar = GetChildVar(pFirstPart, "mainPart", false);

			if (!pVar)
			{
				pVar = new CVariable<bool>;
				pVar->SetName("mainPart");
				pFirstPart->AddVariable(pVar);
			}

			pVar->Set(true);
		}

		AddParts(pParts, m_pVehicle);
	}

	// show/hide stuff according to display settings
	ShowWheels(m_pToolsPanel->ShowsWheels());

	//GetIEditor()->SetModifiedFlag();
	m_pTreeCtrl->SortChildren(hRoot);

	return 0;
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::AddParts(IVariable* pParts, CBaseObject* pParent)
{
	assert(pParts);

	if (!pParts || !pParent)
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "[CVehiclePartsPanel::AddParts] ERROR: called with NULL pointer!");
		return;
	}

	for (int i = 0; i < pParts->GetNumVariables(); ++i)
	{
		IVariable* pPartVar = pParts->GetVariable(i);

		if (!pPartVar)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "[CVehiclePartsPanel::AddParts] ERROR: pPartVar is NULL!");
		}

		// skip unnamed parts
		if (0 == GetChildVar(pPartVar, "name", false))
		{
			continue;
		}

		// create new part object
		CVehiclePart* pPartObj = (CVehiclePart*)GetIEditor()->GetObjectManager()->NewObject("VehiclePart");

		if (!pPartObj)
		{
			continue;
		}

		pPartObj->SetWorldTM(m_pVehicle->GetWorldTM());
		//pPartObj->SetHidden(true);
		pPartObj->SetVehicle(m_pVehicle);
		pPartObj->SetVariable(pPartVar);

		VehicleTreeItem hParentItem;

		// attach to vehicle or parent part, if present
		if (pParent == m_pVehicle)
		{
			m_pVehicle->AttachChild(pPartObj);
			hParentItem = m_hVehicle;
		}
		else
		{
			VeedLog("Attaching part %s to parent %s", pPartObj->GetName(), pParent->GetName());
			pParent->AttachChild(pPartObj);
			hParentItem = (stl::find_in_map(m_partToTree, pParent, STreeItem())).item;
			assert(hParentItem);
		}

		if (IVariable* pMainVar = GetChildVar(pPartVar, "mainPart", false))
		{
			pPartObj->SetMainPart(true);
			m_pMainPart = pPartObj;
		}

		int icon = IVeedObject::GetVeedObject(pPartObj)->GetIconIndex();
		VehicleTreeItem hNewItem = m_pTreeCtrl->InsertItem(pPartObj->GetName(), icon, icon, hParentItem);
		m_pTreeCtrl->SetItemData(hNewItem, (quintptr)pPartObj);
		m_partToTree[pPartObj] = STreeItem(hNewItem, hParentItem);

		pPartObj->signalChanged.Connect(this, &CVehiclePartsPanel::OnObjectEvent);

		// check if the part has a child parts table
		if (IVariable* pChildParts = GetChildVar(pPartVar, pParts->GetName(), false))
		{
			AddParts(pChildParts, pPartObj); // add children
		}

		// create the helper objects for this part
		if (IVariable* pHelpers = GetChildVar(pPartVar, "Helpers"))
		{
			int nOrigHelpers = pHelpers->GetNumVariables();

			for (int h = 0; h < nOrigHelpers; ++h)
			{
				IVariable* pHelper = pHelpers->GetVariable(h);
				IVariable* pName = GetChildVar(pHelper, "name");
				IVariable* pPos = GetChildVar(pHelper, "position");

				if (pName && pPos)
				{
					string name("UNKNOWN");
					Vec3 pos;
					pName->Get(name);
					pPos->Get(pos);

					if (IEntity* pEnt = m_pVehicle->GetCEntity()->GetIEntity())
					{
						pos = pEnt->GetWorldTM().TransformPoint(pos);
					}

					Vec3 dir(FORWARD_DIRECTION);

					if (IVariable* pDir = GetChildVar(pHelper, "direction"))
					{
						pDir->Get(dir);
					}

					CreateHelperObject(pos, dir, name, NOT_UNIQUE, NOT_SELECTED, NOT_EDIT_LABEL, FROM_EDITOR, pHelper);
				}
			}
		}

		// sort children of new part
		m_pTreeCtrl->SortChildren(hNewItem);
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::FillHelpers(IVariablePtr pData)
{
	IVariable* pHelpers = GetChildVar(pData, "Helpers", false);

	if (pHelpers && pHelpers->GetNumVariables() > 0)
	{
		for (int i = 0; i < pHelpers->GetNumVariables(); ++i)
		{
			IVariable* pHelperVar = pHelpers->GetVariable(i);

			if (!pHelperVar)
			{
				CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "[CVehiclePartsPanel::AddHelpers] ERROR: pHelperVar is NULL!");
			}

			IVariable* pName = GetChildVar(pHelperVar, "name");
			IVariable* pPos = GetChildVar(pHelperVar, "position");

			if (pName && pPos)
			{
				string name("UNKNOWN");
				Vec3 pos;
				pName->Get(name);
				pPos->Get(pos);

				if (IEntity* pEnt = m_pVehicle->GetCEntity()->GetIEntity())
				{
					pos = pEnt->GetWorldTM().TransformPoint(pos);
				}

				Vec3 dir(FORWARD_DIRECTION);

				if (IVariable* pDir = GetChildVar(pHelperVar, "direction"))
				{
					pDir->Get(dir);
				}

				CreateHelperObject(pos, dir, name, NOT_UNIQUE, NOT_SELECTED, NOT_EDIT_LABEL, FROM_EDITOR, pHelperVar);
			}
		}
	}

	ShowVeedHelpers(m_pToolsPanel->ShowsVehicleHelpers());
	ShowAssetHelpers(m_pToolsPanel->ShowsAssetHelpers());
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnPaneClose()
{
	ShowAssetHelpers(false);
	//DeleteParts();
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnObjectEvent(const CBaseObject* pObject, const CObjectEvent& event)
{
	if (pObject == m_pVehicle)
	{
		if (event.m_type == OBJECT_ON_DELETE)
		{
			m_pTreeCtrl->DeleteItem(nullptr);
			m_pPropsCtrl->Clear();
		}

		return;
	}

	if (event.m_type == OBJECT_ON_RENAME)
	{
		if (VehicleTreeItem hItem = (stl::find_in_map(m_partToTree, const_cast<CBaseObject*>(pObject), STreeItem())).item)
		{
			m_pTreeCtrl->SetItemText(hItem, pObject->GetName());
		}
	}
	else if (event.m_type == OBJECT_ON_DELETE)
	{
		// remove from tree
		if (VehicleTreeItem hItem = (stl::find_in_map(m_partToTree, const_cast<CBaseObject*>(pObject), STreeItem())).item)
		{
			m_pTreeCtrl->DeleteItem(hItem);
		}

		m_partToTree.erase(const_cast<CBaseObject*>(pObject));
	}
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::DeleteParts()
{
	CScopedSuspendUndo susp;

	// this function is used for cleanup only and therefore must not delete variables
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		if (IVeedObject* pVO = IVeedObject::GetVeedObject(it->first))
		{
			pVO->DeleteVar(false);
		}
	}

	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		// only delete top-level parts, they take care of children
		if ((*it).first->GetParent() == (CBaseObject*)m_pVehicle)
		{
			VeedLog("[CVehiclePartsPanel]: calling delete for %s", it->first->GetName());
			(*it).first->signalChanged.DisconnectObject(this);
			m_pObjMan->DeleteObject(it->first);
		}
	}

	m_partToTree.clear();
	GetIEditor()->SetModifiedFlag();
}

//////////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::ReloadPropsCtrl()
{
	if (m_pPropsCtrl)
		m_pPropsCtrl->Reload();
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnSetPartClass(IVariable* pVar)
{
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnEditWheelMaster()
{
	CWheelMasterDialog dlg;

	IVariable* pMaster = GetOrCreateChildVar(GetVariable(), "WheelMaster");
	GetOrCreateChildVar(pMaster, "SubPartWheel", true, true);

	dlg.SetVariable(pMaster);

	// gather wheel variables
	std::vector<CVehiclePart*> wheels;
	GetWheels(wheels);
	dlg.SetWheels(&wheels);

	if (dlg.DoModal() == IDOK)
	{
		IVariable* pOrigMaster = pMaster->GetVariable(0);
		IVariable* pEditMaster = dlg.GetVariable()->GetVariable(0);

		// save master
		ReplaceChildVars(pEditMaster, pOrigMaster);
	}
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::GetWheels(std::vector<CVehiclePart*>& wheels)
{
	wheels.clear();

	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		if (dynamic_cast<const CVehiclePart*>(it->first))
		{
			CVehiclePart* pPart = (CVehiclePart*)it->first;

			if (pPart->GetPartClass() == PARTCLASS_WHEEL)
			{
				wheels.push_back(pPart);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::NotifyObjectsDeletion(CVehiclePrototype* pProt)
{
	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		(*it).first->signalChanged.DisconnectObject(this);
	}
}

//////////////////////////////////////////////////////////////////////////
void CVehiclePartsPanel::OnScaleHelpers()
{
	CVehicleScaleDialog dlg;
	float scale = 0.f;

	if (dlg.DoModal() != IDOK)
	{
		return;
	}

	scale = dlg.GetScale();

	if (scale <= 0.f)
	{
		CryLog("[VehiclePartsPanel]: scale %f invalid", scale);
		return;
	}

	for (TPartToTreeMap::iterator it = m_partToTree.begin(); it != m_partToTree.end(); ++it)
	{
		IVeedObject* pObj = IVeedObject::GetVeedObject(it->first);

		if (pObj)
		{
			pObj->UpdateScale(scale);
		}
	}
}
