// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "DialogManager.h"

#include <CryAudio/IAudioSystem.h>

#include <QTableWidget>

class CDialogEditorDialog;
class QDropEvent;
class QKeyEvent;
class QMouseEvent;
class QResizeEvent;
class QLabel;

class CDialogScriptView final : public QTableWidget
{
public:
	explicit CDialogScriptView(QWidget* pParent = nullptr);
	~CDialogScriptView() override;

	void                 SetDialogEditor(CDialogEditorDialog* pDialogEditor);
	void                 SetScript(CEditorDialogScript* pScript);
	CEditorDialogScript* GetScript() const { return m_pScript; }
	bool                 IsModified() const { return m_modified; }
	void                 SetModified(bool modified);
	void                 SaveToScript();
	void                 AllowEdit(bool allow);
	bool                 CanAddLine() const;
	bool                 CanDeleteLine() const;
	void                 AddLine(bool forceEnd = false);
	void                 DeleteSelectedLines();
	void                 PlayLine(int index);

	static void OnAudioTriggerFinished(CryAudio::SRequestInfo const* const pAudioRequestInfo);

protected:
	void dropEvent(QDropEvent* pEvent) override;
	void keyPressEvent(QKeyEvent* pEvent) override;
	void mouseDoubleClickEvent(QMouseEvent* pEvent) override;
	void resizeEvent(QResizeEvent* pEvent) override;

private:
	enum EColumn
	{
		eColLine = 0,
		eColActor,
		eColSoundName,
		eColAnimStopWithSound,
		eColAnimUseEx,
		eColAnimType,
		eColAnimName,
		eColFacialExpression,
		eColFacialWeight,
		eColFacialFadeTime,
		eColLookAtSticky,
		eColLookAtTarget,
		eColDelay,
		eColDesc,
		eColumnCount
	};

	void Reload();
	void PopulateRow(int row);
	void CreateResourceEditor(int row, EColumn column, const string& value);
	void OnItemChanged(QTableWidgetItem* pItem);
	void OnCurrentCellChanged(int currentRow, int currentColumn, int previousRow, int previousColumn);
	void OnCellDoubleClicked(int row, int column);
	void OnContextMenu(const QPoint& position);
	void OnHeaderContextMenu(const QPoint& position);
	void UpdateNoItemText();
	void UpdateHelp(int column);
	void StopSound();
	void BrowseAudioTrigger(int row);
	void BrowseFacial(int row);
	void BrowseAG(int row);
	void SetResourceEditorText(int row, EColumn column, const string& value);

	CEditorDialogScript*                         m_pScript;
	CDialogEditorDialog*                         m_pDialogEditor;
	std::vector<CEditorDialogScript::SScriptLine> m_lines;
	std::vector<QString>                         m_columnHelp;
	QLabel*                                      m_pEmptyLabel;
	bool                                         m_modified;
	bool                                         m_editable;
	bool                                         m_updating;

	static CryAudio::ControlId ms_currentPlayLine;
	CryAudio::IObject*         m_pIAudioObject;
};
