// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "GlobalIlluminationWidget.h"

#include <Gizmos/IGizmoManager.h>
#include <IUndoObject.h>
#include <LevelEditor/Tools/EditTool.h>
#include <Objects/DisplayContext.h>
#include <Cry3DEngine/I3DEngine.h>
#include <CryMath/Cry_Camera.h>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace
{
QDoubleSpinBox* AddNumber(QFormLayout* form, const QString& label, const char* name, double minimum, double maximum, double step)
{
	auto* spin = new QDoubleSpinBox();
	spin->setObjectName(name);
	spin->setDecimals(3);
	spin->setRange(minimum, maximum);
	spin->setSingleStep(step);
	spin->setKeyboardTracking(false);
	form->addRow(label, spin);
	return spin;
}

QString FormatBakeTime(float time)
{
	const int minutes = int(time * 60.f + 0.5f) % (24 * 60);
	return QStringLiteral("%1:%2").arg(minutes / 60, 2, 10, QLatin1Char('0')).arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

bool ReadCurrentLevelSettings(StaticDDGI::SSettings& settings, string& error)
{
	const string path = gEnv->p3DEngine->GetLevelFilePath(StaticDDGI::SettingsName);
	return StaticDDGI::ReadSettings(path.c_str(), settings, error);
}

bool SameGrid(const StaticDDGI::SProbeGrid& a, const StaticDDGI::SProbeGrid& b)
{
	return a.origin == b.origin && a.spacing == b.spacing && a.nx == b.nx && a.ny == b.ny && a.nz == b.nz;
}

Vec3 GridCenter(const StaticDDGI::SProbeGrid& grid)
{
	return (grid.origin + grid.Position(grid.ProbeCount() - 1)) * 0.5f;
}

uint32 ScaleProbeCount(uint32 count, float scale)
{
	const float intervals = clamp_tpl(float(count - 1) * scale, 1.f, float(StaticDDGI::MaxAxis - 1));
	return uint32(floorf(intervals + 0.5f)) + 1;
}
}

class CUndoStaticDDGIGrid final : public IUndoObject
{
public:
	CUndoStaticDDGIGrid(CGlobalIlluminationWidget& widget, int row, const StaticDDGI::SProbeGrid& after)
		: m_widget(&widget)
		, m_level(widget.m_levelFile)
		, m_volume(widget.m_settings.volumes[row].name)
		, m_before(widget.m_settings.volumes[row].grid)
		, m_after(after)
	{}

	const char* GetDescription() override { return "Transform Static DDGI Volume"; }
	void Undo(bool) override { Apply(m_after, m_before); }
	void Redo() override { Apply(m_before, m_after); }

private:
	void Apply(const StaticDDGI::SProbeGrid& expected, const StaticDDGI::SProbeGrid& grid)
	{
		if (!m_widget || m_widget->m_levelFile != m_level || !m_widget->m_canEdit)
			return;
		const auto& volumes = m_widget->m_settings.volumes;
		const auto volume = std::find_if(volumes.begin(), volumes.end(), [this](const StaticDDGI::SVolume& item)
		{
			return item.name == m_volume;
		});
		if (volume != volumes.end() && SameGrid(volume->grid, expected))
			m_widget->ApplyVolumeGrid(int(volume - volumes.begin()), grid);
	}

	QPointer<CGlobalIlluminationWidget> m_widget;
	string m_level;
	string m_volume;
	StaticDDGI::SProbeGrid m_before;
	StaticDDGI::SProbeGrid m_after;
};

class CStaticDDGIVolumeTool final : public CEditTool, private ITransformManipulatorOwner
{
public:
	explicit CStaticDDGIVolumeTool(CGlobalIlluminationWidget& widget) : m_widget(&widget)
	{
		m_manipulator = GetIEditor()->GetGizmoManager()->AddManipulator(this);
		m_manipulator->signalBeginDrag.Connect(this, &CStaticDDGIVolumeTool::BeginDrag);
		m_manipulator->signalDragging.Connect(this, &CStaticDDGIVolumeTool::Drag);
		m_manipulator->signalEndDrag.Connect(this, &CStaticDDGIVolumeTool::EndDrag);
	}

	~CStaticDDGIVolumeTool() override
	{
		GetIEditor()->GetGizmoManager()->RemoveManipulator(m_manipulator);
		if (m_dragRow >= 0 && GetIEditor()->GetIUndoManager()->IsUndoRecording())
			GetIEditor()->GetIUndoManager()->Cancel();
		if (m_widget && m_widget->m_viewportTool == this)
		{
			m_widget->m_viewportTool = nullptr;
			const QSignalBlocker blocker(m_widget->m_editVolume);
			m_widget->m_editVolume->setChecked(false);
		}
	}

	string GetDisplayName() const override { return "Edit Static DDGI Volume"; }
	bool IsNeedMoveTool() override { return true; }
	bool MouseCallback(CViewport*, EMouseEvent, POINT&, int) override { return false; }

	void Activate() override
	{
		auto* editorState = GetIEditor()->GetLevelEditorSharedState();
		if (editorState->GetEditMode() != EditMode::Scale)
			editorState->SetEditMode(EditMode::Move);
		UpdateTransform();
	}

	void UpdateTransform()
	{
		if (m_dragRow < 0)
			if (const auto* grid = SelectedGrid())
				m_manipulator->SetCustomTransform(true, Matrix34::CreateTranslationMat(GridCenter(*grid)));
	}

	void Display(SDisplayContext& dc) override
	{
		const auto* grid = m_dragRow >= 0 ? &m_dragGrid : SelectedGrid();
		if (!grid)
			return;
		const auto color = dc.GetColor();
		const auto state = dc.GetState();
		dc.DepthTestOff();
		dc.SetColor(ColorB(255, 192, 64, 255));
		dc.DrawWireBox(grid->origin, grid->Position(grid->ProbeCount() - 1));
		dc.SetColor(color);
		dc.SetState(state);
	}

	bool OnKeyDown(CViewport*, uint32 key, uint32, uint32) override
	{
		if (key != Qt::Key_Escape)
			return false;
		GetIEditor()->GetLevelEditorSharedState()->SetEditTool(nullptr);
		return true;
	}

private:
	using EditMode = CLevelEditorSharedState::EditMode;

	void DeleteThis() override { delete this; }

	const StaticDDGI::SProbeGrid* SelectedGrid() const
	{
		if (!m_widget || !m_widget->m_canEdit)
			return nullptr;
		const int row = m_widget->m_volumes->currentRow();
		if (row < 0 || size_t(row) >= m_widget->m_settings.volumes.size())
			return nullptr;
		const auto& grid = m_widget->m_settings.volumes[row].grid;
		return grid.IsValid() ? &grid : nullptr;
	}

	void GetManipulatorPosition(Vec3& position) override
	{
		const auto* grid = SelectedGrid();
		position = grid ? GridCenter(*grid) : Vec3(ZERO);
	}

	bool IsManipulatorVisible() override
	{
		const auto mode = GetIEditor()->GetLevelEditorSharedState()->GetEditMode();
		return (mode == EditMode::Move || mode == EditMode::Scale) && SelectedGrid();
	}

	void BeginDrag(IDisplayViewport*, ITransformManipulator*, const Vec2i&, int)
	{
		if (const auto* grid = SelectedGrid())
		{
			m_dragRow = m_widget->m_volumes->currentRow();
			m_dragMode = GetIEditor()->GetLevelEditorSharedState()->GetEditMode();
			m_startGrid = m_dragGrid = *grid;
			uint32 otherProbes = 0;
			for (const auto& volume : m_widget->m_settings.volumes)
				if (&volume.grid != grid)
					otherProbes += volume.grid.ProbeCount();
			m_probeBudget = StaticDDGI::MaxProbes - std::min(otherProbes, StaticDDGI::MaxProbes);
		}
	}

	void Drag(IDisplayViewport*, ITransformManipulator*, const SDragData& data)
	{
		if (m_dragRow < 0 || !data.accumulateDelta.IsValid())
			return;
		auto grid = m_startGrid;
		if (m_dragMode == EditMode::Move)
		{
			grid.origin += data.accumulateDelta;
		}
		else
		{
			grid.nx = ScaleProbeCount(grid.nx, data.accumulateDelta.x);
			grid.ny = ScaleProbeCount(grid.ny, data.accumulateDelta.y);
			grid.nz = ScaleProbeCount(grid.nz, data.accumulateDelta.z);
			grid.origin += GridCenter(m_startGrid) - GridCenter(grid);
		}
		if (grid.IsValid() && grid.ProbeCount() <= m_probeBudget)
			m_dragGrid = grid;
	}

	void EndDrag(IDisplayViewport*, ITransformManipulator*)
	{
		const int row = m_dragRow;
		m_dragRow = -1;
		const auto* grid = SelectedGrid();
		if (row >= 0 && grid && row == m_widget->m_volumes->currentRow()
		    && SameGrid(*grid, m_startGrid) && !SameGrid(*grid, m_dragGrid))
		{
			GetIEditor()->GetIUndoManager()->RecordUndo(new CUndoStaticDDGIGrid(*m_widget, row, m_dragGrid));
			m_widget->ApplyVolumeGrid(row, m_dragGrid);
		}
	}

	QPointer<CGlobalIlluminationWidget> m_widget;
	ITransformManipulator* m_manipulator = nullptr;
	int m_dragRow = -1;
	EditMode m_dragMode = EditMode::Move;
	uint32 m_probeBudget = 0;
	StaticDDGI::SProbeGrid m_startGrid;
	StaticDDGI::SProbeGrid m_dragGrid;
};

CGlobalIlluminationWidget::CGlobalIlluminationWidget()
{
	setObjectName("GlobalIlluminationWidget");
	auto* layout = new QVBoxLayout(this);
	m_status = new QLabel();
	m_status->setObjectName("ddgiStatus");
	m_status->setWordWrap(true);
	m_status->setTextFormat(Qt::PlainText);
	layout->addWidget(m_status);
	m_progress = new QProgressBar();
	m_progress->setObjectName("ddgiProgress");
	m_progress->setFormat(tr("%v / %m probe captures"));
	m_progress->hide();
	layout->addWidget(m_progress);

	auto* scroll = new QScrollArea();
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	layout->addWidget(scroll, 1);
	m_controls = new QWidget();
	scroll->setWidget(m_controls);
	auto* content = new QVBoxLayout(m_controls);
	auto* method = new QFormLayout();
	m_mode = new QComboBox();
	m_mode->setObjectName("ddgiMethod");
	m_mode->addItem(tr("Project default"), int(StaticDDGI::EMode::Project));
	m_mode->addItem(tr("SVOGI"), int(StaticDDGI::EMode::Svogi));
	m_mode->addItem(tr("Static DDGI"), int(StaticDDGI::EMode::StaticDDGI));
	method->addRow(tr("Level GI method"), m_mode);
	content->addLayout(method);

	auto* volumes = new QGroupBox(tr("Static DDGI Probe Volumes"));
	auto* volumeLayout = new QVBoxLayout(volumes);
	m_volumes = new QListWidget();
	m_volumes->setObjectName("ddgiVolumes");
	m_volumes->setMaximumHeight(105);
	volumeLayout->addWidget(m_volumes);
	auto* volumeButtons = new QHBoxLayout();
	m_add = new QPushButton(tr("Add Volume"));
	m_add->setObjectName("ddgiAddVolume");
	m_remove = new QPushButton(tr("Remove Volume"));
	volumeButtons->addWidget(m_add);
	volumeButtons->addWidget(m_remove);
	volumeLayout->addLayout(volumeButtons);
	m_editVolume = new QPushButton(tr("Edit in Viewport"));
	m_editVolume->setObjectName("ddgiEditInViewport");
	m_editVolume->setCheckable(true);
	m_editVolume->setToolTip(tr("Use the Move and Scale tools in the viewport. Scaling changes probe counts at the current spacing. Press Esc to finish."));
	volumeLayout->addWidget(m_editVolume);
	m_volumeFields = new QWidget();
	auto* fields = new QFormLayout(m_volumeFields);
	fields->setContentsMargins(0, 0, 0, 0);
	m_name = new QLineEdit();
	m_name->setObjectName("ddgiVolumeName");
	m_name->setMaxLength(128);
	fields->addRow(tr("Name"), m_name);
	const char* axisNames[] = { "X", "Y", "Z" };
	for (int axis = 0; axis < 3; ++axis)
	{
		const QString name = QString::fromLatin1(axisNames[axis]);
		m_origin[axis] = AddNumber(fields, tr("Origin %1 (m)").arg(name), "ddgiOrigin", -1000000, 1000000, 0.25);
		m_origin[axis]->setObjectName(QStringLiteral("ddgiOrigin") + name);
	}
	m_spacing = AddNumber(fields, tr("Probe Spacing (m)"), "ddgiSpacing", 0.25, 1024, 0.25);
	for (int axis = 0; axis < 3; ++axis)
	{
		const QString name = QString::fromLatin1(axisNames[axis]);
		m_counts[axis] = new QSpinBox();
		m_counts[axis]->setObjectName(QStringLiteral("ddgiCount") + name);
		m_counts[axis]->setRange(2, StaticDDGI::MaxAxis);
		m_counts[axis]->setKeyboardTracking(false);
		fields->addRow(tr("Probes %1").arg(name), m_counts[axis]);
	}
	m_irradiance = AddNumber(fields, tr("Bake Irradiance Scale"), "ddgiIrradiance", 0.001, 4, 0.05);
	volumeLayout->addWidget(m_volumeFields);
	m_preview = new QCheckBox(tr("Show Probe Bounds and Positions"));
	m_preview->setObjectName("ddgiPreview");
	volumeLayout->addWidget(m_preview);
	content->addWidget(volumes);

	auto* sampling = new QGroupBox(tr("Static DDGI Sampling"));
	auto* samplingFields = new QFormLayout(sampling);
	m_intensity = AddNumber(samplingFields, tr("Indirect Intensity"), "ddgiIntensity", 0, 4, 0.05);
	m_normalBias = AddNumber(samplingFields, tr("Normal Bias (probe cells)"), "ddgiNormalBias", 0, 0.5, 0.01);
	m_blendWidth = AddNumber(samplingFields, tr("Blend Width (probe cells)"), "ddgiBlendWidth", 0.05, 2, 0.05);
	content->addWidget(sampling);
	content->addStretch();

	auto* actions = new QHBoxLayout();
	m_save = new QPushButton(tr("Save GI Settings"));
	m_save->setObjectName("ddgiSave");
	auto* reload = new QPushButton(tr("Reload"));
	reload->setObjectName("ddgiReload");
	m_bake = new QPushButton(tr("Bake"));
	m_bake->setObjectName("ddgiBake");
	m_cancel = new QPushButton(tr("Cancel Bake"));
	m_cancel->setObjectName("ddgiCancelBake");
	actions->addWidget(m_save);
	actions->addWidget(reload);
	actions->addWidget(m_bake);
	actions->addWidget(m_cancel);
	layout->addLayout(actions);

	connect(m_volumes, &QListWidget::currentRowChanged, this, &CGlobalIlluminationWidget::ShowVolume);
	connect(m_add, &QPushButton::clicked, this, &CGlobalIlluminationWidget::AddVolume);
	connect(m_remove, &QPushButton::clicked, this, &CGlobalIlluminationWidget::RemoveVolume);
	connect(m_editVolume, &QPushButton::toggled, this, &CGlobalIlluminationWidget::SetViewportEditing);
	connect(m_name, &QLineEdit::editingFinished, this, &CGlobalIlluminationWidget::EditSettings);
	connect(m_mode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CGlobalIlluminationWidget::EditSettings);
	for (auto* spin : { m_origin[0], m_origin[1], m_origin[2], m_spacing, m_irradiance, m_intensity, m_normalBias, m_blendWidth })
		connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &CGlobalIlluminationWidget::EditSettings);
	for (auto* spin : m_counts)
		connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &CGlobalIlluminationWidget::EditSettings);
	connect(m_preview, &QCheckBox::toggled, this, &CGlobalIlluminationWidget::Preview);
	connect(m_save, &QPushButton::clicked, this, &CGlobalIlluminationWidget::Save);
	connect(reload, &QPushButton::clicked, this, &CGlobalIlluminationWidget::Reload);
	connect(m_bake, &QPushButton::clicked, this, &CGlobalIlluminationWidget::Bake);
	connect(m_cancel, &QPushButton::clicked, this, &CGlobalIlluminationWidget::Cancel);
	connect(&m_timer, &QTimer::timeout, this, [this, reload]
	{
		if (!m_baking && !isVisible())
		{
			m_timer.stop();
			return;
		}
		if (m_baking)
			if (auto* ddgi = StaticDDGI::GetEditor())
				ddgi->AdvanceBake();
		UpdateStatus();
		reload->setEnabled(m_canEdit && !m_baking);
	});
	Reload();
}

CGlobalIlluminationWidget::~CGlobalIlluminationWidget()
{
	SetViewportEditing(false);
	m_timer.stop();
	if (auto* ddgi = StaticDDGI::GetEditor())
	{
		if (m_levelFile == ddgi->GetEditorStatus().levelFile.c_str())
		{
			if (m_baking)
				ddgi->CancelBake();
			if (m_dirty || m_preview->isChecked())
			{
				StaticDDGI::SSettings saved;
				string error;
				if (ReadCurrentLevelSettings(saved, error))
				{
					StaticDDGI::SEditorText previewError;
					ddgi->PreviewSettings(saved, false, previewError);
				}
			}
		}
	}
}

void CGlobalIlluminationWidget::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnEndSceneOpen:
	case eNotify_OnEndNewScene:
		Reload();
		break;
	case eNotify_OnBeginSceneOpen:
	case eNotify_OnBeginNewScene:
	case eNotify_OnQuit:
	case eNotify_OnBeginGameMode:
	case eNotify_OnBeginSimulationMode:
		SetViewportEditing(false);
		Cancel();
		break;
	default:
		break;
	}
}

void CGlobalIlluminationWidget::showEvent(QShowEvent* event)
{
	QWidget::showEvent(event);
	if (auto* ddgi = StaticDDGI::GetEditor())
		if (m_levelFile != ddgi->GetEditorStatus().levelFile.c_str())
			Reload();
	UpdateStatus();
	m_timer.start(m_baking ? 45 : 200);
}

void CGlobalIlluminationWidget::Reload()
{
	if (m_baking)
		return;
	SetViewportEditing(false);
	m_settings = StaticDDGI::SSettings();
	m_levelFile.clear();
	m_error.clear();
	m_dirty = false;
	if (auto* ddgi = StaticDDGI::GetEditor())
	{
		const auto status = ddgi->GetEditorStatus();
		m_levelFile = status.levelFile.c_str();
		string error;
		if (status.canEdit && !ReadCurrentLevelSettings(m_settings, error))
		{
			m_settings = StaticDDGI::SSettings();
			m_error = QString::fromUtf8(error.c_str());
		}
		else if (status.canEdit)
		{
			StaticDDGI::SEditorText previewError;
			ddgi->PreviewSettings(m_settings, m_preview->isChecked(), previewError);
		}
	}
	ShowSettings(0);
	UpdateStatus();
}

void CGlobalIlluminationWidget::ShowSettings(int selection)
{
	m_populating = true;
	m_mode->setCurrentIndex(m_mode->findData(int(m_settings.lighting.mode)));
	m_intensity->setValue(m_settings.lighting.intensity);
	m_normalBias->setValue(m_settings.lighting.normalBias);
	m_blendWidth->setValue(m_settings.lighting.blendWidth);
	{
		QSignalBlocker blocker(m_volumes);
		m_volumes->clear();
		for (const auto& volume : m_settings.volumes)
			m_volumes->addItem(QString::fromUtf8(volume.name.c_str()));
		if (m_volumes->count())
			m_volumes->setCurrentRow(qBound(0, selection, m_volumes->count() - 1));
	}
	m_populating = false;
	ShowVolume();
}

void CGlobalIlluminationWidget::ShowVolume()
{
	const int row = m_volumes->currentRow();
	m_volumeFields->setEnabled(row >= 0);
	m_remove->setEnabled(row >= 0);
	m_editVolume->setEnabled(row >= 0 && m_canEdit && m_settings.volumes[row].grid.IsValid());
	if (row < 0)
		return;
	m_populating = true;
	const auto& volume = m_settings.volumes[row];
	m_name->setText(QString::fromUtf8(volume.name.c_str()));
	m_origin[0]->setValue(volume.grid.origin.x);
	m_origin[1]->setValue(volume.grid.origin.y);
	m_origin[2]->setValue(volume.grid.origin.z);
	m_spacing->setValue(volume.grid.spacing);
	m_counts[0]->setValue(volume.grid.nx);
	m_counts[1]->setValue(volume.grid.ny);
	m_counts[2]->setValue(volume.grid.nz);
	m_irradiance->setValue(volume.irradianceScale);
	m_populating = false;
	if (m_viewportTool)
		m_viewportTool->UpdateTransform();
}

void CGlobalIlluminationWidget::EditSettings()
{
	if (m_populating || !m_canEdit || m_baking)
		return;
	const QObject* control = sender();
	if (control == m_mode)
		m_settings.lighting.mode = static_cast<StaticDDGI::EMode>(m_mode->currentData().toInt());
	else if (control == m_intensity)
		m_settings.lighting.intensity = float(m_intensity->value());
	else if (control == m_normalBias)
		m_settings.lighting.normalBias = float(m_normalBias->value());
	else if (control == m_blendWidth)
		m_settings.lighting.blendWidth = float(m_blendWidth->value());
	const int row = m_volumes->currentRow();
	if (row >= 0)
	{
		auto& volume = m_settings.volumes[row];
		if (control == m_name)
		{
			volume.name = m_name->text().trimmed().toUtf8().constData();
			m_volumes->item(row)->setText(QString::fromUtf8(volume.name.c_str()));
		}
		else if (control == m_spacing)
			volume.grid.spacing = float(m_spacing->value());
		else if (control == m_irradiance)
			volume.irradianceScale = float(m_irradiance->value());
		uint32* dimensions[] = { &volume.grid.nx, &volume.grid.ny, &volume.grid.nz };
		for (int axis = 0; axis < 3; ++axis)
		{
			if (control == m_origin[axis])
				volume.grid.origin[axis] = float(m_origin[axis]->value());
			else if (control == m_counts[axis])
				*dimensions[axis] = m_counts[axis]->value();
		}
	}
	m_dirty = true;
	if (m_viewportTool)
		m_viewportTool->UpdateTransform();
	Preview();
}

void CGlobalIlluminationWidget::AddVolume()
{
	if (!m_canEdit || m_settings.volumes.size() >= StaticDDGI::MaxVolumes)
		return;
	StaticDDGI::SVolume volume;
	for (unsigned index = 1; ; ++index)
	{
		volume.name.Format("Volume %u", index);
		const auto used = std::find_if(m_settings.volumes.begin(), m_settings.volumes.end(), [&](const StaticDDGI::SVolume& item) { return item.name == volume.name; });
		if (used == m_settings.volumes.end())
			break;
	}
	const auto& camera = gEnv->pSystem->GetViewCamera();
	volume.grid.origin = camera.GetPosition() + camera.GetViewdir() * 4.f;
	m_settings.volumes.push_back(volume);
	m_dirty = true;
	ShowSettings(int(m_settings.volumes.size()) - 1);
	Preview();
}

void CGlobalIlluminationWidget::RemoveVolume()
{
	const int row = m_volumes->currentRow();
	if (row < 0 || !m_canEdit)
		return;
	SetViewportEditing(false);
	m_settings.volumes.erase(m_settings.volumes.begin() + row);
	m_dirty = true;
	ShowSettings(row);
	Preview();
}

void CGlobalIlluminationWidget::SetViewportEditing(bool enabled)
{
	if (enabled)
	{
		const int row = m_volumes->currentRow();
		if (m_canEdit && row >= 0 && m_settings.volumes[row].grid.IsValid())
		{
			m_viewportTool = new CStaticDDGIVolumeTool(*this);
			GetIEditor()->GetLevelEditorSharedState()->SetEditTool(m_viewportTool);
			return;
		}
	}
	if (m_viewportTool)
	{
		auto* editorState = GetIEditor()->GetLevelEditorSharedState();
		if (editorState->GetEditTool() == m_viewportTool)
			editorState->SetEditTool(nullptr);
		m_viewportTool = nullptr;
	}
	const QSignalBlocker blocker(m_editVolume);
	m_editVolume->setChecked(false);
}

void CGlobalIlluminationWidget::ApplyVolumeGrid(int row, const StaticDDGI::SProbeGrid& grid)
{
	m_settings.volumes[row].grid = grid;
	m_dirty = true;
	if (row == m_volumes->currentRow())
		ShowVolume();
	Preview();
}

bool CGlobalIlluminationWidget::Save()
{
	if (auto* ddgi = StaticDDGI::GetEditor())
	{
		if (m_levelFile != ddgi->GetEditorStatus().levelFile.c_str())
			return false;
		StaticDDGI::SEditorText error;
		const bool saved = ddgi->SaveSettings(m_settings, error);
		m_error = QString::fromUtf8(error.c_str());
		if (saved)
			m_dirty = false;
		UpdateStatus();
		return saved;
	}
	return false;
}

void CGlobalIlluminationWidget::Bake()
{
	SetViewportEditing(false);
	if (m_dirty && !Save())
		return;
	if (auto* ddgi = StaticDDGI::GetEditor())
	{
		StaticDDGI::SEditorText error;
		m_baking = m_levelFile == ddgi->GetEditorStatus().levelFile.c_str() && ddgi->StartBake(error);
		m_error = QString::fromUtf8(error.c_str());
		UpdateStatus();
		m_timer.start(45);
	}
}

void CGlobalIlluminationWidget::Cancel()
{
	if (m_baking)
		if (auto* ddgi = StaticDDGI::GetEditor())
			ddgi->CancelBake();
	m_baking = false;
	UpdateStatus();
}

void CGlobalIlluminationWidget::Preview()
{
	if (auto* ddgi = StaticDDGI::GetEditor())
	{
		StaticDDGI::SEditorText error;
		if (m_levelFile == ddgi->GetEditorStatus().levelFile.c_str())
			ddgi->PreviewSettings(m_settings, m_preview->isChecked(), error);
		m_error = QString::fromUtf8(error.c_str());
	}
	UpdateStatus();
}

void CGlobalIlluminationWidget::UpdateStatus()
{
	auto* ddgi = StaticDDGI::GetEditor();
	const auto status = ddgi ? ddgi->GetEditorStatus() : StaticDDGI::SEditorStatus();
	if (m_levelFile != status.levelFile.c_str() && status.canEdit && !m_baking)
	{
		Reload();
		return;
	}
	m_baking = m_baking && status.baking;
	const int updateInterval = m_baking ? 45 : 200;
	if (m_timer.isActive() && m_timer.interval() != updateInterval)
		m_timer.setInterval(updateInterval);
	m_canEdit = status.canEdit && !status.baking && m_levelFile == status.levelFile.c_str();
	m_controls->setEnabled(m_canEdit);
	m_add->setEnabled(m_settings.volumes.size() < StaticDDGI::MaxVolumes);
	const int row = m_volumes->currentRow();
	m_editVolume->setEnabled(m_canEdit && row >= 0 && m_settings.volumes[row].grid.IsValid());
	m_save->setEnabled(m_canEdit && m_dirty);
	m_bake->setEnabled(m_canEdit && status.canBake && !m_settings.volumes.empty());
	m_cancel->setVisible(m_baking);
	m_progress->setVisible(status.baking);
	m_progress->setRange(0, status.totalCaptures);
	m_progress->setValue(status.completedCaptures);

	if (!ddgi || status.levelFile.empty())
	{
		m_status->setText(ddgi ? tr("Open a saved level to edit its GI settings.") : tr("Static DDGI authoring is available with the Windows DX11 renderer."));
		return;
	}
	QStringList lines;
	if (status.preparingSvogi)
		lines << tr("Active GI: Static DDGI while SVOGI is preparing");
	else
		lines << (status.active ? tr("Active GI: Static DDGI") : tr("Active GI: Level SVOGI settings"));
	uint32 probes = 0;
	for (const auto& volume : m_settings.volumes)
		probes += volume.grid.ProbeCount();
	lines << tr("%1 / %2 probes").arg(probes).arg(StaticDDGI::MaxProbes);
	if (status.atlas == StaticDDGI::EAtlasStatus::Outdated)
		lines << tr("Probe settings have changed. Rebake to update the atlas.");
	else if (status.atlas == StaticDDGI::EAtlasStatus::Missing)
	{
		if (m_settings.lighting.mode == StaticDDGI::EMode::StaticDDGI && !status.active)
		{
			lines << (m_settings.volumes.empty()
				? tr("No baked atlas. Add a probe volume and bake to activate Static DDGI.")
				: tr("No baked atlas. Bake the probe volumes to activate Static DDGI."));
		}
		else
			lines << tr("No baked atlas");
	}
	else if (status.atlas == StaticDDGI::EAtlasStatus::Invalid)
		lines << tr("Invalid baked atlas");
	else if (status.atlas == StaticDDGI::EAtlasStatus::Legacy)
		lines << tr("Baked atlas: %1 probes").arg(status.bakedProbes);
	if (!status.bakedPreset.empty())
		lines << tr("Baked at %1 with %2").arg(FormatBakeTime(status.bakedTime), QString::fromUtf8(status.bakedPreset.c_str()));
	if (!status.canBake && status.canEdit)
		lines << tr("Baking requires tiled deferred shading.");
	if (m_dirty)
		lines << tr("Unsaved GI settings");
	if (!status.message.empty())
		lines << QString::fromUtf8(status.message.c_str());
	if (status.baking)
		lines << tr("%1 / %2 probe captures").arg(status.completedCaptures).arg(status.totalCaptures);
	if (!m_error.isEmpty())
		lines << m_error;
	m_status->setText(lines.join(QLatin1Char('\n')));
}
