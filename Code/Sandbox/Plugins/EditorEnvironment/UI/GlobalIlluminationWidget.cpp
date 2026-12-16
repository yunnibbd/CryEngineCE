// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "GlobalIlluminationWidget.h"

#include <Gizmos/IGizmoManager.h>
#include <IUndoObject.h>
#include <LevelEditor/Tools/EditTool.h>
#include <Objects/BaseObject.h>
#include <Objects/DisplayContext.h>
#include <Objects/ISelectionGroup.h>
#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/IRenderNode.h>
#include <Cry3DEngine/IStatObj.h>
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
	return a.origin == b.origin && a.spacing == b.spacing && a.nx == b.nx && a.ny == b.ny && a.nz == b.nz
	    && Quat::IsEquivalent(a.rotation, b.rotation, 1e-6f);
}

uint32 ScaleProbeCount(uint32 count, float scale)
{
	const float intervals = clamp_tpl(float(count - 1) * scale, 1.f, float(StaticDDGI::MaxAxis - 1));
	return uint32(floorf(intervals + 0.5f)) + 1;
}

AABB SelectedStaticModelBounds(const ISelectionGroup& selection, Quat& rotation)
{
	AABB worldBounds(AABB::RESET);
	AABB rotatedBounds(AABB::RESET);
	Quat heading(IDENTITY);
	for (int index = 0; index < selection.GetCount(); ++index)
	{
		const CBaseObject& object = *selection.GetObject(index);
		IRenderNode* node = object.GetEngineNode();
		Matrix34A slotTransform(IDENTITY);
		const IStatObj* model = node ? node->GetEntityStatObj(0, &slotTransform) : nullptr;
		if (!model)
			continue;
		// Use the brush's editor transform, including changes waiting for the render node.
		const Matrix34 modelToWorld = node->GetRenderNodeType() == eERType_Brush ? object.GetWorldTM() : Matrix34(slotTransform);
		const AABB& localBounds = model->GetAABB();
		const bool useModelBounds = modelToWorld.IsValid() && !localBounds.IsReset() && localBounds.min.IsValid() && localBounds.max.IsValid();
		const AABB modelBounds = useModelBounds ? AABB::CreateTransformedAABB(modelToWorld, localBounds) : node->GetBBox();
		if (modelBounds.IsReset() || !modelBounds.min.IsValid() || !modelBounds.max.IsValid())
			continue;
		if (worldBounds.IsReset())
		{
			// Keep the fitted Z axis vertical so the bottom layer can follow terrain clearance.
			const Vec3 x = modelToWorld.GetColumn0();
			if (x.IsValid() && x.x * x.x + x.y * x.y > 1e-6f)
				heading = Quat::CreateRotationZ(atan2f(x.y, x.x));
		}
		worldBounds.Add(modelBounds);
		const Matrix34 worldToGrid(Matrix33(!heading), Vec3(ZERO));
		if (useModelBounds)
			rotatedBounds.Add(AABB::CreateTransformedAABB(worldToGrid * modelToWorld, localBounds));
		else
			rotatedBounds.Add(AABB::CreateTransformedAABB(worldToGrid, modelBounds));
	}
	if (!worldBounds.IsReset() && !rotatedBounds.IsReset())
	{
		const Vec3 worldSize = worldBounds.GetSize();
		const Vec3 rotatedSize = rotatedBounds.GetSize();
		if (rotatedSize.x * rotatedSize.y < worldSize.x * worldSize.y * 0.999f)
		{
			rotation = heading;
			return rotatedBounds;
		}
	}
	return worldBounds;
}

uint32 FitProbeCount(float size, float spacing)
{
	const float intervals = clamp_tpl(ceilf(size / spacing), 1.f, float(StaticDDGI::MaxAxis));
	return uint32(intervals) + 1;
}

float FitProbeBaseToTerrain(const StaticDDGI::SProbeGrid& grid, I3DEngine& engine, float clearance)
{
	float base = grid.origin.z;
	if (engine.GetITerrain())
	{
		const float terrainSize = float(engine.GetTerrainSize());
		for (uint32 index = 0; index < grid.nx * grid.ny; ++index)
		{
			const Vec3 point = grid.Position(index);
			if (point.x >= 0.f && point.y >= 0.f && point.x < terrainSize && point.y < terrainSize
			    && !engine.GetTerrainHole(point.x, point.y))
				base = std::max(base, engine.GetTerrainElevation(point.x, point.y) + clearance);
		}
	}
	return base;
}

bool FitProbeGrid(const AABB& bounds, const Quat& rotation, I3DEngine& engine, uint32 budget, StaticDDGI::SProbeGrid& result)
{
	constexpr float minSpacing = 0.25f;
	constexpr float maxSpacing = 1024.f;
	constexpr float targetIntervals = 6.f;
	const Vec3 size = bounds.GetSize();
	const Vec3 center = bounds.GetCenter();
	const float longestSide = std::max(size.x, std::max(size.y, size.z));
	float spacing = clamp_tpl(ceilf(longestSide / (targetIntervals * minSpacing)) * minSpacing, minSpacing, maxSpacing);
	for (;;)
	{
		StaticDDGI::SProbeGrid grid;
		grid.spacing = spacing;
		grid.rotation = rotation;
		const float margin = spacing * 0.25f;
		const float clearance = std::min(margin, 0.35f);
		grid.nx = FitProbeCount(size.x + 2.f * margin, spacing);
		grid.ny = FitProbeCount(size.y + 2.f * margin, spacing);
		if (grid.nx <= StaticDDGI::MaxAxis && grid.ny <= StaticDDGI::MaxAxis && 2 * grid.nx * grid.ny <= budget)
		{
			grid.origin = rotation * Vec3(center.x - 0.5f * spacing * (grid.nx - 1), center.y - 0.5f * spacing * (grid.ny - 1), bounds.min.z);
			grid.origin.z = FitProbeBaseToTerrain(grid, engine, clearance);
			grid.nz = FitProbeCount(bounds.max.z + margin - grid.origin.z, spacing);
			if (grid.IsValid() && grid.ProbeCount() <= budget && grid.origin.z <= bounds.max.z + margin)
			{
				result = grid;
				return true;
			}
		}
		if (spacing == maxSpacing)
			return false;
		spacing = std::min(2.f * spacing, maxSpacing);
	}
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
		if (editorState->GetEditMode() != EditMode::Scale && editorState->GetEditMode() != EditMode::Rotate)
			editorState->SetEditMode(EditMode::Move);
		UpdateTransform();
	}

	void UpdateTransform()
	{
		if (m_dragRow < 0)
			if (const auto* grid = SelectedGrid())
				m_manipulator->SetCustomTransform(true, Matrix34(Matrix33(grid->rotation), grid->Center()));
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
		dc.PushMatrix(Matrix34(Matrix33(grid->rotation), grid->origin));
		dc.DrawWireBox(Vec3(ZERO), grid->Size());
		dc.PopMatrix();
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
		position = grid ? grid->Center() : Vec3(ZERO);
	}

	bool IsManipulatorVisible() override
	{
		const auto mode = GetIEditor()->GetLevelEditorSharedState()->GetEditMode();
		return (mode == EditMode::Move || mode == EditMode::Scale || mode == EditMode::Rotate) && SelectedGrid();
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
		else if (m_dragMode == EditMode::Rotate)
		{
			const Quat delta = Quat::CreateRotationXYZ(Ang3(data.accumulateDelta));
			const auto coordSystem = GetIEditor()->GetLevelEditorSharedState()->GetCoordSystem();
			grid.rotation = coordSystem == CLevelEditorSharedState::CoordSystem::View
				? delta * grid.rotation : grid.rotation * delta;
			grid.rotation.Normalize();
			grid.origin += m_startGrid.Center() - grid.Center();
		}
		else
		{
			grid.nx = ScaleProbeCount(grid.nx, data.accumulateDelta.x);
			grid.ny = ScaleProbeCount(grid.ny, data.accumulateDelta.y);
			grid.nz = ScaleProbeCount(grid.nz, data.accumulateDelta.z);
			grid.origin += m_startGrid.Center() - grid.Center();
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
	auto* fitSelection = new QPushButton(tr("Fit to Selection"));
	fitSelection->setObjectName("ddgiFitSelection");
	fitSelection->setToolTip(tr("Fit the current volume to the selected static models, using their heading when it gives a tighter fit. Raise the bottom probes above terrain."));
	volumeLayout->addWidget(fitSelection);
	m_editVolume = new QPushButton(tr("Edit in Viewport"));
	m_editVolume->setObjectName("ddgiEditInViewport");
	m_editVolume->setCheckable(true);
	m_editVolume->setToolTip(tr("Use Move, Rotate and Scale in the viewport. Scaling changes probe counts at the current spacing. Press Esc to finish."));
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
	for (int axis = 0; axis < 3; ++axis)
	{
		const QString name = QString::fromLatin1(axisNames[axis]);
		m_rotation[axis] = AddNumber(fields, tr("Rotation %1 (degrees)").arg(name), "ddgiRotation", -180, 180, 1);
		m_rotation[axis]->setObjectName(QStringLiteral("ddgiRotation") + name);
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
	m_relocate = new QCheckBox(tr("Relocate blocked probes"));
	m_relocate->setObjectName("ddgiRelocateBlockedProbes");
	m_relocate->setToolTip(tr("Move probes out of terrain or solid static geometry within their grid cells during baking. Skip probes that still have no free position."));
	fields->addRow(m_relocate);
	volumeLayout->addWidget(m_volumeFields);
	m_refine = new QPushButton(tr("Add Detail Grid"));
	m_refine->setObjectName("ddgiRefine");
	m_refine->setToolTip(tr("Find a cell near walls or a ceiling in the current volume and add a grid with half its spacing."));
	volumeLayout->addWidget(m_refine);
	m_preview = new QCheckBox(tr("Show Probe Bounds and Positions"));
	m_preview->setObjectName("ddgiPreview");
	m_preview->setToolTip(tr("Green probes are usable, amber probes are relocated, and red probes are blocked."));
	volumeLayout->addWidget(m_preview);
	content->addWidget(volumes);

	auto* sampling = new QGroupBox(tr("Static DDGI Sampling"));
	auto* samplingFields = new QFormLayout(sampling);
	m_intensity = AddNumber(samplingFields, tr("Indirect Intensity"), "ddgiIntensity", 0, 4, 0.05);
	m_normalBias = AddNumber(samplingFields, tr("Normal Bias (probe cells)"), "ddgiNormalBias", 0, 0.5, 0.01);
	m_blendWidth = AddNumber(samplingFields, tr("Blend Width (probe cells)"), "ddgiBlendWidth", 0.05, 2, 0.05);
	m_bounces = new QSpinBox();
	m_bounces->setRange(1, 4);
	m_bounces->setObjectName("ddgiBounces");
	m_bounces->setToolTip(tr("One bounce for previews. Each extra bounce captures the probes again."));
	samplingFields->addRow(tr("Bake Bounces"), m_bounces);
	m_fineVisibility = new QCheckBox(tr("16 x 16 Visibility"));
	m_fineVisibility->setObjectName("ddgiFineVisibility");
	m_fineVisibility->setToolTip(tr("Increase the resolution of the distance map. Irradiance stays at 8 x 8. Requires a new bake."));
	samplingFields->addRow(m_fineVisibility);
	content->addWidget(sampling);
	m_bakeSelection = new QPushButton(tr("Bake Selected Area"));
	m_bakeSelection->setObjectName("ddgiBakeSelection");
	m_bakeSelection->setToolTip(tr("Rebake around the selected level objects. Falls back to a full bake if intermediate bounces cannot be reused."));
	content->addWidget(m_bakeSelection);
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
	connect(fitSelection, &QPushButton::clicked, this, &CGlobalIlluminationWidget::FitToSelection);
	connect(m_editVolume, &QPushButton::toggled, this, &CGlobalIlluminationWidget::SetViewportEditing);
	connect(m_name, &QLineEdit::editingFinished, this, &CGlobalIlluminationWidget::EditSettings);
	connect(m_mode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CGlobalIlluminationWidget::EditSettings);
	for (auto* spin : { m_spacing, m_irradiance, m_intensity, m_normalBias, m_blendWidth })
		connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &CGlobalIlluminationWidget::EditSettings);
	for (int axis = 0; axis < 3; ++axis)
	{
		connect(m_origin[axis], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &CGlobalIlluminationWidget::EditSettings);
		connect(m_rotation[axis], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &CGlobalIlluminationWidget::EditSettings);
		connect(m_counts[axis], QOverload<int>::of(&QSpinBox::valueChanged), this, &CGlobalIlluminationWidget::EditSettings);
	}
	connect(m_relocate, &QCheckBox::toggled, this, &CGlobalIlluminationWidget::EditSettings);
	connect(m_preview, &QCheckBox::toggled, this, &CGlobalIlluminationWidget::Preview);
	connect(m_save, &QPushButton::clicked, this, &CGlobalIlluminationWidget::Save);
	connect(reload, &QPushButton::clicked, this, [this] { Reload(true); });
	connect(m_bounces, QOverload<int>::of(&QSpinBox::valueChanged), this, &CGlobalIlluminationWidget::EditSettings);
	connect(m_fineVisibility, &QCheckBox::toggled, this, &CGlobalIlluminationWidget::EditSettings);
	connect(m_refine, &QPushButton::clicked, this, [this]
	{
		if (auto* ddgi = StaticDDGI::GetEditor())
		{
			StaticDDGI::SProbeGrid grid;
			StaticDDGI::SEditorText error;
			if (ddgi->SuggestDetailGrid(m_settings, uint32(m_volumes->currentRow()), grid, error))
				AppendVolume(grid);
			else
			{
				m_error = QString::fromUtf8(error.c_str());
				UpdateStatus();
			}
		}
	});
	connect(m_bakeSelection, &QPushButton::clicked, this, [this]
	{
		const auto* selection = GetIEditor()->GetISelectionGroup();
		if (!selection || !selection->GetCount())
		{
			m_error = tr("Select the changed objects in the level before baking an area.");
			UpdateStatus();
			return;
		}
		const AABB bounds = selection->GetBounds();
		BeginBake(&bounds);
	});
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
		{
			if (auto* ddgi = StaticDDGI::GetEditor())
				ddgi->AdvanceBake();
		}
		else if (m_canEdit && (!m_lastSceneCheck.isValid() || m_lastSceneCheck.elapsed() >= 2000))
		{
			if (auto* ddgi = StaticDDGI::GetEditor())
				ddgi->CheckScene();
			m_lastSceneCheck.start();
		}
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

void CGlobalIlluminationWidget::Reload(bool reloadAtlas)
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
			if (reloadAtlas)
				ddgi->ReloadAtlas();
			m_lastSceneCheck.invalidate();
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
	m_bounces->setValue(int(m_settings.bounces));
	m_fineVisibility->setChecked(m_settings.fineVisibility);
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
	const Ang3 angles(volume.grid.rotation);
	for (int axis = 0; axis < 3; ++axis)
		m_rotation[axis]->setValue(RAD2DEG(angles[axis]));
	m_spacing->setValue(volume.grid.spacing);
	m_counts[0]->setValue(volume.grid.nx);
	m_counts[1]->setValue(volume.grid.ny);
	m_counts[2]->setValue(volume.grid.nz);
	m_irradiance->setValue(volume.irradianceScale);
	m_relocate->setChecked(volume.relocateBlockedProbes);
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
	else if (control == m_bounces)
		m_settings.bounces = uint32(m_bounces->value());
	else if (control == m_fineVisibility)
		m_settings.fineVisibility = m_fineVisibility->isChecked();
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
		else if (control == m_relocate)
			volume.relocateBlockedProbes = m_relocate->isChecked();
		else if (control == m_rotation[0] || control == m_rotation[1] || control == m_rotation[2])
		{
			const Vec3 center = volume.grid.Center();
			const Ang3 angles(DEG2RAD(float(m_rotation[0]->value())), DEG2RAD(float(m_rotation[1]->value())), DEG2RAD(float(m_rotation[2]->value())));
			volume.grid.rotation = Quat::CreateRotationXYZ(angles);
			volume.grid.origin += center - volume.grid.Center();
			// Update the origin without resetting the spin box the user is editing.
			m_populating = true;
			for (int axis = 0; axis < 3; ++axis)
				m_origin[axis]->setValue(volume.grid.origin[axis]);
			m_populating = false;
		}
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
	StaticDDGI::SProbeGrid grid;
	const auto& camera = gEnv->pSystem->GetViewCamera();
	grid.origin = camera.GetPosition() + camera.GetViewdir() * 4.f;
	AppendVolume(grid);
}

void CGlobalIlluminationWidget::AppendVolume(const StaticDDGI::SProbeGrid& grid)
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
	volume.grid = grid;
	volume.relocateBlockedProbes = true;
	m_settings.volumes.push_back(volume);
	m_dirty = true;
	ShowSettings(int(m_settings.volumes.size()) - 1);
	Preview();
}

void CGlobalIlluminationWidget::FitToSelection()
{
	if (!m_canEdit || m_baking)
		return;
	Quat rotation(IDENTITY);
	const AABB bounds = SelectedStaticModelBounds(*GetIEditor()->GetISelectionGroup(), rotation);
	if (bounds.IsReset() || bounds.IsEmpty())
	{
		m_error = tr("Select a static model in the level to fit a probe volume.");
		UpdateStatus();
		return;
	}

	const int row = m_volumes->currentRow();
	uint32 otherProbes = 0;
	for (int index = 0; index < int(m_settings.volumes.size()); ++index)
		if (index != row)
			otherProbes += m_settings.volumes[index].grid.ProbeCount();
	const uint32 budget = StaticDDGI::MaxProbes - std::min(otherProbes, StaticDDGI::MaxProbes);
	StaticDDGI::SProbeGrid grid;
	if (!FitProbeGrid(bounds, rotation, *gEnv->p3DEngine, budget, grid))
	{
		m_error = tr("Could not fit the selection above the terrain within the level's probe budget.");
		UpdateStatus();
		return;
	}

	SetViewportEditing(false);
	const QSignalBlocker blocker(m_preview);
	m_preview->setChecked(true);
	if (row < 0)
	{
		AppendVolume(grid);
		return;
	}
	if (SameGrid(m_settings.volumes[row].grid, grid))
	{
		Preview();
		return;
	}
	const CUndo undo("Fit Static DDGI Volume to Selection");
	if (CUndo::IsRecording())
		CUndo::Record(new CUndoStaticDDGIGrid(*this, row, grid));
	ApplyVolumeGrid(row, grid);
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
	BeginBake(nullptr);
}

void CGlobalIlluminationWidget::BeginBake(const AABB* selection)
{
	SetViewportEditing(false);
	if (m_dirty && !Save())
		return;
	if (auto* ddgi = StaticDDGI::GetEditor())
	{
		StaticDDGI::SEditorText error;
		m_baking = m_levelFile == ddgi->GetEditorStatus().levelFile.c_str()
		        && (selection ? ddgi->StartLocalBake(*selection, error) : ddgi->StartBake(error));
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
	m_bakeSelection->setEnabled(m_bake->isEnabled());
	m_refine->setEnabled(m_canEdit && row >= 0 && m_settings.volumes.size() < StaticDDGI::MaxVolumes);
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
	if (status.bakedProbes)
	{
		lines << tr("Baked: %1/%2 usable (%3%), %4 relocated")
			.arg(status.usableProbes).arg(status.bakedProbes)
			.arg(100.0 * status.usableProbes / status.bakedProbes, 0, 'f', 1).arg(status.relocatedProbes);
		const QString bottom = tr("Bottom layer: %1/%2 usable").arg(status.usableBottomProbes).arg(status.bottomProbes);
		lines << (status.usableBottomProbes < status.bottomProbes ? tr("%1. Check terrain and obstacles.").arg(bottom) : bottom);
	}
	if (status.atlas == StaticDDGI::EAtlasStatus::Outdated)
		lines << tr("%1 Rebake to update the atlas.").arg(QString::fromUtf8(status.outdatedReason.c_str()));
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
		lines << (status.bakedProbes ? tr("No usable probes in the baked atlas.") : tr("Invalid baked atlas"));
	else if (status.atlas == StaticDDGI::EAtlasStatus::Legacy)
		lines << tr("Legacy bake. Rebake to enable change detection.");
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
