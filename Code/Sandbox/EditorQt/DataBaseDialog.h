// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "IDataBaseItem.h"

#include <EditorFramework/Editor.h>

class CEntityProtLibDialog;
class QTabWidget;

#define DATABASE_VIEW_NAME "DataBase View"
#define DATABASE_VIEW_VER  "1.00"

//////////////////////////////////////////////////////////////////////////
// Pages of the data base dialog. The page implementations are being
// migrated independently; this small interface keeps the Qt container
// decoupled from their temporary native-window representation.
//////////////////////////////////////////////////////////////////////////
class CDataBaseDialogPage
{
public:
	virtual ~CDataBaseDialogPage() = default;

	virtual void SetActive(bool bActive) = 0;
	virtual void Update() = 0;
	virtual QWidget* GetWidget() { return nullptr; }
	virtual bool     TrySelectItem(IDataBaseItem*) { return false; }
	virtual void     ReloadLibraries() {}
	virtual void     SelectLibraryByName(const string&) {}
};

/** Qt container for the legacy library pages.
 *
 * The former MFC tab dialog has been removed. Individual library pages are
 * displayed directly as native QWidget pages.
 */
class CDataBaseDialog final : public CDockableEditor
{
	Q_OBJECT

public:
	explicit CDataBaseDialog(QWidget* pParent = nullptr);
	~CDataBaseDialog() override;

	static CDataBaseDialog* Open();

	const char* GetEditorName() const override { return DATABASE_VIEW_NAME; }
	QRect       GetPaneRect() override { return QRect(0, 0, 800, 500); }

	CDataBaseDialogPage* SelectDialog(EDataBaseItemType type, IDataBaseItem* pItem = nullptr);
	CDataBaseDialogPage* GetPage(int num);
	int                  GetSelection() const { return m_selectedCtrl; }

	void                 AddTab(const char* szTitle, CDataBaseDialogPage* pPage);
	CDataBaseDialogPage* GetCurrent() const;
	void                 Update();

private:
	void Activate(CDataBaseDialogPage* pPage, bool bActive);
	void Select(int num);

	QTabWidget*                       m_pTabWidget { nullptr };
	std::vector<CDataBaseDialogPage*> m_windows;
	int                               m_selectedCtrl { -1 };
};
