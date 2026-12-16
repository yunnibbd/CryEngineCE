// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryRenderer/StaticDDGISettings.h>
#include <IEditor.h>
#include <QTimer>
#include <QElapsedTimer>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QSpinBox;
class CStaticDDGIVolumeTool;
class CUndoStaticDDGIGrid;

class CGlobalIlluminationWidget final : public QWidget, private IAutoEditorNotifyListener
{
public:
	CGlobalIlluminationWidget();
	~CGlobalIlluminationWidget() override;

private:
	friend class CStaticDDGIVolumeTool;
	friend class CUndoStaticDDGIGrid;

	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;
	void showEvent(QShowEvent* event) override;
	void Reload(bool reloadAtlas = false);
	void ShowSettings(int selection);
	void ShowVolume();
	void EditSettings();
	void AddVolume();
	void AppendVolume(const StaticDDGI::SProbeGrid& grid);
	void FitToSelection();
	void RemoveVolume();
	void SetViewportEditing(bool enabled);
	void ApplyVolumeGrid(int row, const StaticDDGI::SProbeGrid& grid);
	bool Save();
	void Bake();
	void BeginBake(const AABB* selection);
	void Cancel();
	void UpdateStatus();
	void Preview();

	StaticDDGI::SSettings m_settings;
	string m_levelFile;
	QString m_error;
	QTimer m_timer;
	QElapsedTimer m_lastSceneCheck;
	bool m_populating = false;
	bool m_dirty = false;
	bool m_baking = false;
	bool m_canEdit = false;
	CStaticDDGIVolumeTool* m_viewportTool = nullptr;

	QWidget* m_controls = nullptr;
	QWidget* m_volumeFields = nullptr;
	QComboBox* m_mode = nullptr;
	QListWidget* m_volumes = nullptr;
	QLineEdit* m_name = nullptr;
	QDoubleSpinBox* m_origin[3] = {};
	QDoubleSpinBox* m_rotation[3] = {};
	QSpinBox* m_counts[3] = {};
	QDoubleSpinBox* m_spacing = nullptr;
	QDoubleSpinBox* m_irradiance = nullptr;
	QDoubleSpinBox* m_intensity = nullptr;
	QDoubleSpinBox* m_normalBias = nullptr;
	QDoubleSpinBox* m_blendWidth = nullptr;
	QCheckBox* m_relocate = nullptr;
	QCheckBox* m_preview = nullptr;
	QPushButton* m_add = nullptr;
	QPushButton* m_remove = nullptr;
	QPushButton* m_editVolume = nullptr;
	QPushButton* m_save = nullptr;
	QPushButton* m_bake = nullptr;
	QPushButton* m_bakeSelection = nullptr;
	QPushButton* m_refine = nullptr;
	QSpinBox* m_bounces = nullptr;
	QCheckBox* m_fineVisibility = nullptr;
	QPushButton* m_cancel = nullptr;
	QLabel* m_status = nullptr;
	QProgressBar* m_progress = nullptr;
};
