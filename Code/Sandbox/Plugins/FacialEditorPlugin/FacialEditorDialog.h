// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

//#include "FacialEditorView.h"
#include "FacialPreviewDialog.h"
#include "FacialPreviewOptionsDialog.h"
#include "FacialSlidersDialog.h"
#include "FacialExpressionsDialog.h"
#include "FacialSequenceDialog.h"
#include "FacialEdContext.h"
#include "FacialJoystickDialog.h"
#include "FacialVideoFrameDialog.h"
#include "ReportDialog.h"
#include <CryCore/Containers/VectorMap.h>
#include <CryCore/StlUtils.h>
#include <QtViewPane.h>

#define FACIAL_EDITOR_NAME "Facial Editor"
#define FACIAL_EDITOR_VER  "1.00"

class QCloseEvent;
class QDockWidget;
class QWheelEvent;

struct IFacialEditor
{
	virtual ~IFacialEditor() {}

	virtual int         GetNumMorphTargets() const = 0;
	virtual const char* GetMorphTargetName(int index) const = 0;
	virtual void        PreviewEffector(int index, float value) = 0;
	virtual void        ClearAllPreviewEffectors() = 0;
	virtual void        SetForcedNeckRotation(const Quat& rotation) = 0;
	virtual void        SetForcedEyeRotation(const Quat& rotation, EyeType eye) = 0;
	virtual int         GetJoystickCount() const = 0;
	virtual const char* GetJoystickName(int joystickIndex) const = 0;
	virtual void        SetJoystickPosition(int joystickIndex, float x, float y) = 0;
	virtual void        GetJoystickPosition(int joystickIndex, float& x, float& y) const = 0;
	virtual void        LoadJoystickFile(const char* filename) = 0;
	virtual void        LoadCharacter(const char* filename) = 0;
	virtual void        LoadSequence(const char* filename) = 0;
	virtual void        SetVideoFrameResolution(int width, int height, int bpp) = 0;
	virtual int         GetVideoFramePitch() = 0;
	virtual void*       GetVideoFrameBits() = 0;
	virtual void        ShowVideoFramePane() = 0;
};

//////////////////////////////////////////////////////////////////////////
//
// Main Dialog for Facial Editor.
//
//////////////////////////////////////////////////////////////////////////
class CFacialEditorDialog : public CDockableWindow, public IFacialEdListener, public IFacialEditor
{
public:
	explicit CFacialEditorDialog(QWidget* pParent = nullptr);
	~CFacialEditorDialog();
	const char* GetPaneTitle() const override { return FACIAL_EDITOR_NAME; }

	// IFacialEditor
	virtual int         GetNumMorphTargets() const;
	virtual const char* GetMorphTargetName(int index) const;
	virtual void        PreviewEffector(int index, float value);
	virtual void        ClearAllPreviewEffectors();
	virtual void        SetForcedNeckRotation(const Quat& rotation);
	virtual void        SetForcedEyeRotation(const Quat& rotation, EyeType eye);
	virtual int         GetJoystickCount() const;
	virtual const char* GetJoystickName(int joystickIndex) const;
	virtual void        SetJoystickPosition(int joystickIndex, float x, float y);
	virtual void        GetJoystickPosition(int joystickIndex, float& x, float& y) const;
	virtual void        LoadJoystickFile(const char* filename);
	virtual void        LoadCharacter(const char* filename);
	virtual void        LoadSequence(const char* filename);
	virtual void        SetVideoFrameResolution(int width, int height, int bpp);
	virtual int         GetVideoFramePitch();
	virtual void*       GetVideoFrameBits();
	virtual void        ShowVideoFramePane();

	// IEditorNotifyListener
	//virtual void OnEditorNotifyEvent( EEditorNotifyEvent event );

protected:
	void closeEvent(QCloseEvent* pEvent) override;
	void wheelEvent(QWheelEvent* pEvent) override;
	void SetProjectTitle(string& title);

	void OnProjectNew();
	void OnProjectOpen();
	void OnProjectSave();
	void OnProjectSaveAs();

	void OnLibraryNew();
	void OnLibraryOpen();
	void OnLibrarySave();
	void OnLibrarySaveAs();
	void OnLibraryExport();
	void OnLibraryImport();
	void OnLibraryBatchUpdateLibraries();

	void OnSequenceNew();
	void OnSequenceOpen();
	void OnSequenceSave();
	void OnSequenceSaveAs();
	void OnSequenceLoadSound();
	void OnSequenceLoadSkeletonAnimation();
	void OnSequenceLipSync();
	void OnSequenceExportSelectedExpressions();
	void OnSequenceImportExpressions();
	void OnSequenceBatchUpdateSequences();
	void OnSequenceLoadVideoExtractedSequence();
	void OnSequenceLoadVideoIgnoreSequence();
	void OnSequenceLoadC3DFile();
	void OnSeqenceLoadGroupFile();
	void OnSequenceImportFBX();

	void OnJoysticksNew();
	void OnJoysticksOpen();
	void OnJoysticksSave();
	void OnJoysticksSaveAs();
	void OnCreateExpressionFromCurrentPositions();

	void OnLoadCharacter();

	void OnBatchProcess_PhonemeExtraction();
	void OnBatchProcess_ApplyExpression();

	void OnMorphCheck();

protected:
	void OnStartStop();
	void OnNextKey();
	void OnPrevKey();
	void OnNextFrame();
	void OnPrevFrame();
	void OnKeyAll();
	void OnSelectAll();

	class PhonemeExtractionSoundEntry
	{
	public:
		const char* sOriginalActorLine;
		const char* sUtf8TranslatedActorLine;
	};
	typedef VectorMap<string, PhonemeExtractionSoundEntry, stl::less_stricmp<const char*>> PhonemeExtractionSoundDatabase;
	void                                CreatePhonemeExtractionSoundDatabase(PhonemeExtractionSoundDatabase& db);
	string                              MakeSafeText(const string& text);

	virtual void                        OnFacialEdEvent(EFacialEdEvent event, IFacialEffector* pEffector, int nChannelCount, IFacialAnimChannel** ppChannels);

	void                                SetContext(CFacialEdContext* pContext);
	bool                                SaveCurrentProject(bool bSaveAs = false);
	bool                                SaveCurrentLibrary(bool bSaveAs = false);
	bool                                SaveCurrentSequence(bool bSaveAs = false);
	bool                                SaveCurrentJoysticks(bool bSaveAs = false);
	void                                MakeNewProject();
	bool                                CloseCurrentSequence();
	bool                                CloseCurrentLibrary();
	bool                                CloseCurrentJoysticks();

	void                                UpdateVideoSequencePlayback(float time);
	void                                MergeVideoExtractedSequence(const char* filename, float startTime, bool loadSequence = true);
	void                                LoadGroupFile(const char* filename);
	void                                LoadC3DFile(const char* filename);
	void                                LoadFBXToSequence(const char* filename);

	void                                DisplayCurrentVideoFrame();

	_smart_ptr<IFacialEffectorsLibrary> CreateLibraryOfSelectedEffectors();
	void                                UpdateSkeletonAnimText();

	// Helper Functions, do not call directly - Call ::LoadFBXToSequence instead
	bool ImportFBXAsSequence(IFacialAnimSequence* newSequence, const char* filename);

private:
	void BuildUi();
	void BuildMenus();
	void LoadSettings();
	void SaveSettings();

	CFacialPreviewDialog*        m_panePreview;
	QDockWidget*                 m_pPreviewDock;
	CFacialPreviewOptionsDialog* m_panePreviewOptions;
	QDockWidget*                 m_pPreviewOptionsDock;
	CFacialExpressionsDialog*   m_paneExpressions;
	QDockWidget*                m_pExpressionsDock;
	CFacialSlidersDialog*       m_paneSliders;
	QDockWidget*                m_pSlidersDock;
	CFacialSequenceDialog       m_paneSequence;
	QDockWidget*                m_pSequenceDock;
	CFacialJoystickDialog*       m_paneJoysticks;
	QDockWidget*                 m_pJoysticksDock;
	CFacialVideoFrameDialog*     m_paneVideoFrame;
	QDockWidget*                 m_pVideoFrameDock;

	string                      m_lastCharacter;
	string                      m_lastSequence;
	string                      m_lastLibrary;
	string                      m_lastProject;

	CFacialEdContext*           m_pContext;
	CReportDialog               m_morphCheckReportDialog;
	CReport                     m_morphCheckReport;
};
