// Copyright 2019-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "ConstantsWidget.h"
#include "EnvironmentEditor.h"
#include "PathTracingPanel.h"

#include <Serialization/PropertyTreeLegacy/PropertyTreeModel.h>
#include <Serialization/QPropertyTreeLegacy/QPropertyTreeLegacy.h>
#include <IUndoObject.h>

#include <CryRenderer/StaticDDGISettings.h>
#include <CrySerialization/IArchiveHost.h>

#include <QCloseEvent>
#include <QTimer>
#include <QVBoxLayout>

class CConstantsWidget::CUndoConstPropTreeCommand : public IUndoObject
{
public:
	CUndoConstPropTreeCommand(const CEnvironmentEditor& envEditor, CConstantsWidget* pParentWnd)
		: m_envEditor(envEditor)
		, m_pParentWnd(pParentWnd)
	{
		ITimeOfDay::IPreset* const pPreset = m_envEditor.GetPreset();
		gEnv->pSystem->GetArchiveHost()->SaveBinaryBuffer(m_undoState, Serialization::SStruct(pPreset->GetConstants()));

		m_connection = QObject::connect(m_pParentWnd, &QWidget::destroyed, [this]()
		{
			m_pParentWnd = nullptr;
		});
	}

	~CUndoConstPropTreeCommand()
	{
		if (m_pParentWnd)
		{
			QObject::disconnect(m_connection);
		}
	}
private:
	virtual const char* GetDescription() override { return "Set Environment constant properties"; }

	virtual void        Undo(bool bUndo = true) override
	{
		if (!m_pParentWnd)
		{
			return;
		}

		if (bUndo)
		{
			ITimeOfDay::IPreset* const pPreset = m_envEditor.GetPreset();
			gEnv->pSystem->GetArchiveHost()->SaveBinaryBuffer(m_redoState, Serialization::SStruct(pPreset->GetConstants()));
		}

		ApplyState(m_undoState);
	}

	virtual void Redo() override
	{
		if (!m_pParentWnd)
		{
			return;
		}

		ApplyState(m_redoState);
	}

	void ApplyState(const DynArray<char>& state)
	{
		ITimeOfDay::IPreset* const pPreset = m_envEditor.GetPreset();
		if (!pPreset) return;
		// Constants tree undo must not roll back a separate path tracing edit.
		auto* tracing = pPreset->GetConstants().GetPathTracingPreset();
		const auto keep = tracing ? *tracing : CryPathTracing::Preset{};
		gEnv->pSystem->GetArchiveHost()->LoadBinaryBuffer(Serialization::SStruct(pPreset->GetConstants()), state.data(), state.size());
		if (tracing) *tracing = keep;
		m_pParentWnd->OnChanged();
	}

	DynArray<char>            m_undoState;
	DynArray<char>            m_redoState;
	const CEnvironmentEditor& m_envEditor;
	CConstantsWidget*         m_pParentWnd;
	QMetaObject::Connection   m_connection;
};

CConstantsWidget::CConstantsWidget(CController& controller)
	: m_controller(controller)
{
	m_pPropertyTree = new QPropertyTreeLegacy(this);
	m_pPropertyTree->setHideSelection(false);
	m_pPropertyTree->setUndoEnabled(false, false);
	m_pPropertyTree->setMinimumWidth(300);

	QVBoxLayout* const pLayout = new QVBoxLayout;
	pLayout->setContentsMargins(QMargins(0, 0, 0, 0));
	pLayout->addWidget(m_pPropertyTree, 1);
	m_pathTracing = new CPathTracingPanel([this](const CryPathTracing::Preset& settings)
	{
		auto& editor = m_controller.GetEditor();
		auto* preset = editor.GetPreset();
		if (!preset || preset != &editor.GetTimeOfDay()->GetCurrentPreset()) return;
		auto& constants = preset->GetConstants();
		if (auto* target = constants.GetPathTracingPreset())
		{
			*target = settings;
			constants.ApplyPathTracingPreset();
			m_pathTracing->Attach(target);
			editor.GetAssetBeingEdited()->SetModified(true);
		}
	}, this);
	pLayout->addWidget(m_pathTracing);
	setLayout(pLayout);

	connect(m_pPropertyTree, &QPropertyTreeLegacy::signalChanged, this, &CConstantsWidget::OnChanged);
	connect(m_pPropertyTree, &QPropertyTreeLegacy::signalBeginUndo, this, &CConstantsWidget::OnBeginUndo);
	connect(m_pPropertyTree, &QPropertyTreeLegacy::signalEndUndo, this, &CConstantsWidget::OnEndUndo);
	connect(m_pPropertyTree, &QPropertyTreeLegacy::signalSerialized, this, [this](Serialization::IArchive& ar)
	{
		if (!ar.isOutput() || !m_staticDDGIActive)
			return;

		// The property tree hides rows with empty labels. The preset data stays in the model.
		for (const auto& row : *m_pPropertyTree->model()->root())
		{
			const char* name = row->name();
			if (strcmp(name, "TotalIllumination") == 0 || strcmp(name, "TotalIlluminationAdv") == 0)
				row->setLabel("");
		}
	});

	m_controller.signalAssetOpened.Connect(this, &CConstantsWidget::OnAssetOpened);
	m_controller.signalAssetClosed.Connect(this, &CConstantsWidget::OnAssetClosed);
	m_controller.signalPlaybackModeChanged.Connect(this, &CConstantsWidget::OnPlaybackModeChanged);
	GetISystem()->GetISystemEventDispatcher()->RegisterListener(this, "CConstantsWidget");

	if (m_controller.GetEditor().GetPreset())
	{
		// The window is opened through Window->Panels->... command
		OnAssetOpened();
	}
}

CConstantsWidget::~CConstantsWidget()
{
	GetISystem()->GetISystemEventDispatcher()->RemoveListener(this);
}

void CConstantsWidget::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	UpdateGiVisibility();
}

void CConstantsWidget::OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR)
{
	if (event != ESYSTEM_EVENT_STATIC_DDGI_CHANGED || !isVisible())
		return;

	const auto giEvent = static_cast<EStaticDDGIEvent>(wparam);
	if (giEvent == EStaticDDGIEvent::DdgiActive || giEvent == EStaticDDGIEvent::SvogiActive)
	{
		QTimer::singleShot(0, this, [this]
		{
			if (isVisible())
				UpdateGiVisibility();
		});
	}
}

void CConstantsWidget::UpdateGiVisibility()
{
	const auto* ddgi = StaticDDGI::GetEditor();
	const bool active = ddgi && ddgi->GetEditorStatus().active;
	if (m_staticDDGIActive != active)
	{
		m_staticDDGIActive = active;
		m_pPropertyTree->revert();
	}
}

void CConstantsWidget::OnAssetOpened()
{
	auto& editor = m_controller.GetEditor();
	m_pPropertyTree->attach(Serialization::SStruct(editor.GetPreset()->GetConstants()));
	m_pathTracing->Attach(editor.GetPreset()->GetConstants().GetPathTracingPreset());
	RestoreTreeState(editor, m_pPropertyTree, "ConstantsTree");
}

void CConstantsWidget::OnAssetClosed()
{
	SaveTreeState(m_controller.GetEditor(), m_pPropertyTree, "ConstantsTree");
	m_pPropertyTree->detach();
	m_pathTracing->Attach(nullptr);
}

void CConstantsWidget::OnBeginUndo()
{
	GetIEditor()->GetIUndoManager()->Begin();
	GetIEditor()->GetIUndoManager()->RecordUndo(new CUndoConstPropTreeCommand(m_controller.GetEditor(), this));
}

void CConstantsWidget::OnEndUndo(bool acceptUndo)
{
	if (acceptUndo)
	{
		GetIEditor()->GetIUndoManager()->Accept("Update Environment Constants");
	}
	else
	{
		GetIEditor()->GetIUndoManager()->Cancel();
	}
}

void CConstantsWidget::OnChanged()
{
	auto& editor = m_controller.GetEditor();
	ITimeOfDay* const pTimeOfDay = editor.GetTimeOfDay();

	if (editor.GetPreset() == &pTimeOfDay->GetCurrentPreset())
	{
		m_pPropertyTree->revert();
		pTimeOfDay->ConstantsChanged();
		m_pathTracing->Attach(editor.GetPreset()->GetConstants().GetPathTracingPreset());
		editor.GetAssetBeingEdited()->SetModified(true);
	}
}

void CConstantsWidget::OnPlaybackModeChanged(PlaybackMode newMode)
{
	m_pPropertyTree->setEnabled(newMode == PlaybackMode::Edit);
	m_pathTracing->setEnabled(newMode == PlaybackMode::Edit);
}

void CConstantsWidget::closeEvent(QCloseEvent* pEvent)
{
	pEvent->accept();

	m_controller.signalAssetOpened.DisconnectObject(this);
	m_controller.signalAssetClosed.DisconnectObject(this);
	m_controller.signalPlaybackModeChanged.DisconnectObject(this);
}
