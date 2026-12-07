// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "GlobalIlluminationWidget.h"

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
}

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
	m_settings.volumes.erase(m_settings.volumes.begin() + row);
	m_dirty = true;
	ShowSettings(row);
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
		lines << tr("No baked atlas");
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
