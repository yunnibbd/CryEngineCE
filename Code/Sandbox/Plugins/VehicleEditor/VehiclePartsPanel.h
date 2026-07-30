// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "PropertyCtrlExt.h"

#include "VehicleDialogComponent.h"

#include <QWidget>

class CVehicleEditorDialog;
class CVehicleHelper;
class CVehiclePart;
class CVehiclePartsPanel;
class CVehicleSeat;
class CVehicleWeapon;
class CPartsToolsPanel;
class CVehicleTreeWidget;
class QSplitter;

/*!
 * CVehiclePartsPanel
 */
class CVehiclePartsPanel : public QWidget, public IVehicleDialogComponent
{
public:
	CVehiclePartsPanel(CVehicleEditorDialog* pDialog, QWidget* pParent = nullptr);
	virtual ~CVehiclePartsPanel();

	// VehicleEditorComponent
	void          UpdateVehiclePrototype(CVehiclePrototype* pProt);
	void          OnPaneClose();
	void          NotifyObjectsDeletion(CVehiclePrototype* pProt);

	void          UpdateVariables();
	void          ReloadTreeCtrl();
	void          OnApplyChanges(IVariable* pVar);
	void          OnObjectEvent(const CBaseObject* pObject, const CObjectEvent& event);
	void          DeleteTreeObjects(const SObjectTypeQuery& typeQuery);
	CVehiclePart* GetPartForHelper(CVehicleHelper* pHelper);

	void          ReloadPropsCtrl();
	void          OnSetPartClass(IVariable* pVar);

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

	void OnItemRClick(const QPoint& point);
	void OnHelperNew();
	void OnHelperRename();
	void OnHelperRenameDone(VehicleTreeItem item);
	void OnSelect(VehicleTreeItem item);
	void OnPartNew();
	void OnPartSelect();
	void OnSeatNew();
	void OnDeleteItem();
	void OnPrimaryWeaponNew();
	void OnSecondaryWeaponNew();
	void OnDisplaySeats();
	void OnEditWheelMaster();
	void OnComponentNew();
	void OnScaleHelpers();

	void            DeleteObject(CBaseObject* pObj);

	int             FillParts(IVariablePtr pData);
	void            AddParts(IVariable* pParts, CBaseObject* pParent);
	void            FillHelpers(IVariablePtr pData);
	void            FillAssetHelpers();
	void            RemoveAssetHelpers();
	void            FillSeats();
	void            FillComps(IVariablePtr pData);

	void            ShowAssetHelpers(bool bShow);
	void            ShowAssetHelpers();
	void            HideAssetHelpers();

	void            ShowVeedHelpers(bool bShow);
	void            ShowSeats(bool bShow);
	void            ShowWheels(bool bShow);
	void            ShowComps(bool bShow);

	CVehicleHelper* CreateHelperObject(const Vec3& pos, const Vec3& dir, const string& name, bool unique, bool select, bool editLabel, bool isFromAsset, IVariable* pHelperVar = 0);
	void            CreateHelpersFromStatObj(IStatObj* pObj, CVehiclePart* pParent);
	CVehicleWeapon* CreateWeapon(int weaponType, CVehicleSeat* pSeat, IVariable* pVar = 0);

	void            DeleteSeats();
	void            DeleteParts();
	CVehiclePart*   FindPart(const string& name);
	void            DumpPartTreeMap();

	void            ShowObject(TPartToTreeMap::iterator it, bool bShow);

	VehicleTreeItem InsertTreeItem(CBaseObject* pObj, CBaseObject* pParent, bool select = false);
	VehicleTreeItem InsertTreeItem(CBaseObject* pObj, VehicleTreeItem parent, bool select = false);
	void            DeleteTreeItem(TPartToTreeMap::iterator it);

	CVehiclePart*   GetMainPart();
	IVariable*      GetVariable();
	void            GetWheels(std::vector<CVehiclePart*>& wheels);

	CVehiclePrototype* m_pVehicle;

	// pointer to main dialog
	CVehicleEditorDialog* m_pDialog;

	TPartToTreeMap&       m_partToTree;

	// controls
	CPropertyCtrlExt* m_pPropsCtrl;
	CVehicleTreeWidget* m_pTreeCtrl;
	VehicleTreeItem     m_hVehicle;
	QSplitter*          m_pHorizontalSplitter;
	QSplitter*          m_pVerticalSplitter;

	CBaseObject*     m_pSelItem;

	CVehiclePart*    m_pMainPart;

	IObjectManager*  m_pObjMan;

	CPartsToolsPanel* m_pToolsPanel;
	friend class CPartsToolsPanel;

	IVariablePtr m_pRootVar;
	CVarBlock    m_classBlock;

	BOOL         m_bSeats;
};
