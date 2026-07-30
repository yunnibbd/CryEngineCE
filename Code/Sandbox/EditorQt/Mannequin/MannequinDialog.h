// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Mannequin/Controls/FragmentBrowser.h"
#include "Mannequin/Controls/PreviewerPage.h"
#include "Mannequin/Controls/FragmentEditorPage.h"
#include "Mannequin/Controls/SequenceBrowser.h"
#include "Mannequin/Controls/TransitionBrowser.h"
#include "Mannequin/Controls/TransitionEditorPage.h"
#include "Mannequin/MannErrorReportDialog.h"

#include <Controls/PropertiesPanel.h>
#include <EditorFramework/Editor.h>

class CMannequinFileChangeWriter;
class QAction;
class QSplitter;
class QTabWidget;

class CMannequinDialog : public CDockableEditor, public IEditorNotifyListener
{
	Q_OBJECT

public:
	explicit CMannequinDialog(QWidget* pParent = nullptr);
	~CMannequinDialog() override;

	const char* GetEditorName() const override { return "Mannequin Editor"; }
	QRect       GetPaneRect() override { return QRect(0, 0, 1200, 800); }
	bool        CanQuit(std::vector<string>& unsavedChanges) override;

	static CMannequinDialog* GetCurrentInstance()      { return s_pMannequinDialog; }

	SMannequinContexts*      Contexts()                { return &m_contexts; }
	CFragmentEditorPage*     FragmentEditor()          { return &m_wndFragmentEditorPage; }
	CTransitionEditorPage*   TransitionEditor()        { return &m_wndTransitionEditorPage; }
	CPreviewerPage*          Previewer()               { return &m_wndPreviewerPage; }
	CFragmentBrowser*        FragmentBrowser() const   { return m_wndFragmentBrowser; }
	CTransitionBrowser*      TransitionBrowser()       { return m_wndTransitionBrowser; }

	bool                     PreviewFileLoaded() const { return m_bPreviewFileLoaded; }

	void                     Update();

	void                     LoadNewPreviewFile(const char* previewFile);

	bool                     EnableContextData(const EMannequinEditorMode editorMode, const int scopeContext);
	void                     ClearContextData(const EMannequinEditorMode editorMode, const int scopeContextID);

	void                     EditFragment(FragmentID fragID, const SFragTagState& tagState, int contextID = -1);
	void                     EditFragmentByKey(const struct CFragmentKey& key, int contextID = -1);
	void                     StopEditingFragment();

	void                     FindFragmentReferences(const string& fragmentName);
	void                     FindTagReferences(const string& tagName);
	void                     FindClipReferences(const struct CClipKey& key);

	void                     EditTransitionByKey(const struct CFragmentKey& key, int contextID = -1);

	bool                     CheckChangedData();

	void                     OnMoveLocator(EMannequinEditorMode editorMode, uint32 refID, const char* locatorName, const QuatT& transform);

	void                     SetKeyProperty(const char* propertyName, const char* propertyValue);

	void                     SetTagState(const TagState& tagState);
	void                     PopulateTagList();
	void                     SetTagStateOnCtrl();

	void                     ResavePreviewFile();

	void                     UpdateForFragment();
	void                     ShowFragmentEditor();
	void                     ShowTransitionEditor();
	void                     ShowPreviewer();
	void                     ShowErrorReport();
	void                     ShowFragmentsPane();
	void                     ShowTransitionsPane();
	bool                     IsFragmentEditorActive() const;
	bool                     IsTransitionEditorActive() const;
	bool                     IsPreviewerActive() const;

protected:
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;

	bool         SavePreviewFile(const char* filename);
	bool         LoadPreviewFile(const char* filename, XmlNodeRef& xmlSequenceNode);

	void         EnableContextEditor(bool enable);

	bool         InitialiseToPreviewFile(const char* previewFile);

	void         GetTagStateFromCtrl(std::vector<SFragTagState>& outFragTagStates) const;
	void         OnInternalVariableChange(IVariable* pVar);

public:
	void Validate();
	void Validate(const SScopeContextData& contextDef);

	void OnRender();
	void LaunchTagDefinitionEditor() { OnTagDefinitionEditor(); }

private:
	void         BuildInterface();
	void         BuildMenus(class QVBoxLayout* pRootLayout);
	QAction*     AddMenuAction(class QMenu* pMenu, uint32 commandId, const char* text, void (CMannequinDialog::*callback)());

	void         OnMenuLoadPreviewFile();
	void         OnContexteditor();
	void         OnAnimDBEditor();
	void         OnTagDefinitionEditor();
	void         OnSave();
	void         OnReexportAll();
	void         OnNewSequence();
	void         OnLoadSequence();
	void         OnSaveSequence();
	void         OnViewFragmentEditor();
	void         OnViewPreviewer();
	void         OnViewTransitionEditor();
	void         OnViewErrorReport();

	void         OnToolsListUsedAnimations();
	void         OnToolsListUsedAnimationsForCurrentPreview();

	void         LoadLayoutFromXML();
	void         SaveLayoutToXML();
	void         LoadPanels();
	void         LoadCheckboxes();

	void         EnableMenuCommand(uint32 commandId, bool enable);

	void         OnFragmentBrowserScopeContextChanged();
	void         UpdateAnimationDBEditorMenuItemEnabledState();

	void         LoadMannequinFolder();

	void         RefreshAndActivateErrorReport();

	void         ClearContextEntities();
	void         ClearContextViewData();
	void         ReloadContextEntities();

public:
	static const int s_minPanelSize;

private:
	CFragmentEditorPage                         m_wndFragmentEditorPage;
	CTransitionEditorPage                       m_wndTransitionEditorPage;
	CPreviewerPage                              m_wndPreviewerPage;

	CPropertiesPanel*                           m_wndTagsPanel { nullptr };
	CFragmentBrowser*                           m_wndFragmentBrowser { nullptr };
	CSequenceBrowser*                           m_wndSequenceBrowser { nullptr };
	CTransitionBrowser*                         m_wndTransitionBrowser { nullptr };
	CMannErrorReportDialog*                     m_wndErrorReport { nullptr };
	QSplitter*                                  m_pMainSplitter { nullptr };
	QSplitter*                                  m_pFragmentSplitter { nullptr };
	QTabWidget*                                 m_pBrowserTabs { nullptr };
	QTabWidget*                                 m_pEditorTabs { nullptr };
	int                                         m_fragmentEditorTab { -1 };
	int                                         m_transitionEditorTab { -1 };
	int                                         m_previewerTab { -1 };
	int                                         m_errorReportTab { -1 };
	std::map<uint32, QAction*>                   m_menuActions;

	SMannequinContexts                          m_contexts;
	bool                                        m_bPreviewFileLoaded;

	std::unique_ptr<CMannequinFileChangeWriter> m_pFileChangeWriter;

	static CMannequinDialog*                    s_pMannequinDialog;
	std::vector<const CTagDefinition*>          m_lastFragTagDefVec;
	bool                                        m_bRefreshingTagCtrl;
	std::vector<TSmartPtr<CVarBlock>>           m_tagVarsVec;

	std::vector<CTagControl>                    m_tagControlsVec;
	std::vector<CTagControl>                    m_fragTagControlsVec;

	XmlNodeRef                                  m_historyBackup;

	XmlNodeRef                                  m_LayoutFromXML;
};

enum
{
	BITMAP_ERROR      = 0,
	BITMAP_WARNING    = 1,
	BITMAP_COMMENT    = 2,

	COLUMN_MAIL_ICON  = 0,
	COLUMN_CHECK_ICON = 2,

	ID_REPORT_CONTROL = 100
};

const string MANNEQUIN_FOLDER         = "Animations/Mannequin/ADB/";
