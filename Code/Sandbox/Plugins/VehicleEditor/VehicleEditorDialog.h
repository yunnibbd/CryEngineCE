// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <list>

#include "VehicleDialogComponent.h"
#include "QtViewPane.h"

class CVehiclePrototype;
class CVehicleMovementPanel;
class CVehiclePartsPanel;
class CVehicleFXPanel;
class CVehiclePaintsPanel;
class QPushButton;
class QTabWidget;

//////////////////////////////////////////////////////////////////////////
//
// Main Dialog for Veed, the Vehicle Editor.
//
//////////////////////////////////////////////////////////////////////////
class CVehicleEditorDialog : public CDockableWidget
{
public:
	explicit CVehicleEditorDialog(QWidget* pParent = nullptr);
	~CVehicleEditorDialog() override;

	const char* GetPaneTitle() const override { return "Vehicle Editor"; }

	CVehiclePartsPanel*    GetPartsPanel()    { return m_partsPanel; }
	CVehicleMovementPanel* GetMovementPanel() { return m_movementPanel; }

	// vehicle logic
	void               SetVehiclePrototype(CVehiclePrototype* pProt);
	CVehiclePrototype* GetVehiclePrototype() { return m_pVehicle; }

	bool               ApplyToVehicle(string filename = "", bool mergeFile = true);

	void               OnPrototypeEvent(const CBaseObject* pObject, const CObjectEvent& event);
	void               OnEntityEvent(const CBaseObject* pObject, const CObjectEvent& event);

	void               GetObjectsByClass(const SObjectTypeQuery& typeQuery, std::vector<CBaseObject*>& objects);

protected:
	void OnFileNew();
	void OnFileOpen();
	void OnFileSave();
	void OnFileSaveAs();
	void OnMovementEdit();
	void OnPartsEdit();
	void OnFXEdit();
	void OnModsEdit();
	void OnPaintsEdit();

	void                    OnPropsSelChanged(IVariable* pVariable);
	void                    DeleteEditorObjects();
	void                    EnableEditingLinks(bool enable);
	bool                    OpenVehicle(bool silent = false);

private:

	void DestroyVehiclePrototype();

	// data
	CVehiclePrototype* m_pVehicle;

	typedef std::list<IVehicleDialogComponent*> TVeedComponent;
	TVeedComponent         m_panels;
	CVehicleMovementPanel* m_movementPanel;
	CVehiclePartsPanel*    m_partsPanel;
	CVehicleFXPanel*       m_FXPanel;
	CVehiclePaintsPanel*   m_paintsPanel;
	QTabWidget*            m_pTabs;
	QPushButton*           m_pSaveButton;
	QPushButton*           m_pSaveAsButton;
	QPushButton*           m_pModificationsButton;

	// Map of library items to tree ctrl.
	TPartToTreeMap m_partToTree;

	friend class CVehiclePartsPanel;
	friend class CVehicleFXPanel;
	friend class CVehicleMovementPanel;
};
