// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "AlembicCompileDialog.h"
#include "Util/EditorUtils.h"

#include <CrySystem/File/ICryPak.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleValidator>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <limits>

CAlembicCompileDialog::CAlembicCompileDialog(const XmlNodeRef config, QWidget* pParent)
	: QDialog(pParent ? pParent : QApplication::activeWindow())
{
	BuildUi();
	m_config = LoadConfig("", config);

	m_blockCompressionFormatCombo->addItem(QStringLiteral("store"));
	m_blockCompressionFormatCombo->addItem(QStringLiteral("deflate"));
	m_blockCompressionFormatCombo->addItem(QStringLiteral("lz4hc"));

	std::vector<string> presetFiles;
	SDirectoryEnumeratorHelper dirHelper;
	dirHelper.ScanDirectoryRecursive("", "%EDITOR%/Presets/GeomCache", "*.cbc", presetFiles);

	for (const string& file : presetFiles)
	{
		m_presets.push_back(LoadConfig(PathUtil::GetFileName(file).c_str(), XmlHelpers::LoadXmlFromFile(file)));
		m_presetComboBox->addItem(QString::fromUtf8(m_presets.back().m_name.c_str()));
	}

	m_presetComboBox->addItem(tr("(Custom)"));

	SetFromConfig(m_config);
	UpdatePresetSelection();
	UpdateEnabledStates();
	ConnectSignals();
}

void CAlembicCompileDialog::BuildUi()
{
	setWindowTitle(tr("Compile Alembic"));

	m_presetComboBox = new QComboBox(this);
	m_blockCompressionFormatCombo = new QComboBox(this);
	m_yUpRadio = new QRadioButton(tr("Y-axis up"), this);
	m_zUpRadio = new QRadioButton(tr("Z-axis up"), this);
	m_faceSetNumberingBase0Radio = new QRadioButton(tr("0-based"), this);
	m_faceSetNumberingBase1Radio = new QRadioButton(tr("1-based"), this);
	m_playbackFromMemoryCheckBox = new QCheckBox(tr("Playback from Memory"), this);
	m_meshPredictionCheckBox = new QCheckBox(tr("Use Mesh Prediction"), this);
	m_useBFramesCheckBox = new QCheckBox(tr("Use Bi-Directional Prediction"), this);
	m_indexFrameDistanceEdit = new QLineEdit(this);
	m_positionPrecisionEdit = new QLineEdit(this);

	m_indexFrameDistanceEdit->setValidator(new QIntValidator(0, std::numeric_limits<int>::max(), m_indexFrameDistanceEdit));
	auto* pPositionValidator = new QDoubleValidator(0.0, std::numeric_limits<double>::max(), 12, m_positionPrecisionEdit);
	pPositionValidator->setNotation(QDoubleValidator::StandardNotation);
	m_positionPrecisionEdit->setValidator(pPositionValidator);

	auto* pPresetGroup = new QGroupBox(tr("Preset"), this);
	auto* pPresetLayout = new QVBoxLayout(pPresetGroup);
	pPresetLayout->addWidget(m_presetComboBox);

	auto* pCompilationGroup = new QGroupBox(tr("Compilation Settings"), this);
	auto* pCompilationLayout = new QHBoxLayout(pCompilationGroup);
	pCompilationLayout->addWidget(m_yUpRadio);
	pCompilationLayout->addWidget(m_zUpRadio);
	pCompilationLayout->addStretch();

	auto* pRuntimeGroup = new QGroupBox(tr("Runtime Settings"), this);
	auto* pRuntimeLayout = new QVBoxLayout(pRuntimeGroup);
	pRuntimeLayout->addWidget(m_playbackFromMemoryCheckBox);

	auto* pFaceSetGroup = new QGroupBox(tr("Face Set Numbering"), this);
	auto* pFaceSetLayout = new QHBoxLayout(pFaceSetGroup);
	pFaceSetLayout->addWidget(m_faceSetNumberingBase0Radio);
	pFaceSetLayout->addWidget(m_faceSetNumberingBase1Radio);
	pFaceSetLayout->addStretch();

	auto* pCompressionGroup = new QGroupBox(tr("Compression Settings"), this);
	auto* pCompressionLayout = new QFormLayout(pCompressionGroup);
	pCompressionLayout->addRow(tr("Block Compression:"), m_blockCompressionFormatCombo);
	pCompressionLayout->addRow(tr("Precision (mm):"), m_positionPrecisionEdit);
	pCompressionLayout->addRow(m_meshPredictionCheckBox);
	pCompressionLayout->addRow(m_useBFramesCheckBox);
	pCompressionLayout->addRow(tr("Index Frame Distance:"), m_indexFrameDistanceEdit);

	auto* pSettingsLayout = new QHBoxLayout;
	auto* pLeftLayout = new QVBoxLayout;
	pLeftLayout->addWidget(pPresetGroup);
	pLeftLayout->addWidget(pCompilationGroup);
	pLeftLayout->addWidget(pRuntimeGroup);
	pLeftLayout->addWidget(pFaceSetGroup);
	pSettingsLayout->addLayout(pLeftLayout);
	pSettingsLayout->addWidget(pCompressionGroup);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(pButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addLayout(pSettingsLayout);
	pMainLayout->addWidget(pButtons);
}

void CAlembicCompileDialog::ConnectSignals()
{
	connect(m_yUpRadio, &QRadioButton::toggled, this, [this](bool checked)
	{
		if (checked)
			OnRadioYUp();
	});
	connect(m_zUpRadio, &QRadioButton::toggled, this, [this](bool checked)
	{
		if (checked)
			OnRadioZUp();
	});
	connect(m_faceSetNumberingBase0Radio, &QRadioButton::toggled, this, [this](bool checked)
	{
		if (checked)
			OnFaceSetNumberingBase0();
	});
	connect(m_faceSetNumberingBase1Radio, &QRadioButton::toggled, this, [this](bool checked)
	{
		if (checked)
			OnFaceSetNumberingBase1();
	});
	connect(m_playbackFromMemoryCheckBox, &QCheckBox::toggled, this, [this](bool) { OnPlaybackFromMemory(); });
	connect(m_meshPredictionCheckBox, &QCheckBox::toggled, this, [this](bool) { OnMeshPredictionCheckBox(); });
	connect(m_useBFramesCheckBox, &QCheckBox::toggled, this, [this](bool) { OnUseBFramesCheckBox(); });
	connect(m_blockCompressionFormatCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::activated), this, [this](int) { OnBlockCompressionSelected(); });
	connect(m_presetComboBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::activated), this, [this](int) { OnPresetSelected(); });
	connect(m_indexFrameDistanceEdit, &QLineEdit::textChanged, this, [this](const QString&) { OnIndexFrameDistanceChanged(); });
	connect(m_positionPrecisionEdit, &QLineEdit::textChanged, this, [this](const QString&) { OnPositionPrecisionChanged(); });
}

void CAlembicCompileDialog::SetFromConfig(const SConfig& config)
{
	const QSignalBlocker presetBlocker(m_presetComboBox);
	const QSignalBlocker compressionBlocker(m_blockCompressionFormatCombo);
	const QSignalBlocker yAxisBlocker(m_yUpRadio);
	const QSignalBlocker zAxisBlocker(m_zUpRadio);
	const QSignalBlocker faceSet0Blocker(m_faceSetNumberingBase0Radio);
	const QSignalBlocker faceSet1Blocker(m_faceSetNumberingBase1Radio);
	const QSignalBlocker playbackBlocker(m_playbackFromMemoryCheckBox);
	const QSignalBlocker meshPredictionBlocker(m_meshPredictionCheckBox);
	const QSignalBlocker bFramesBlocker(m_useBFramesCheckBox);
	const QSignalBlocker indexDistanceBlocker(m_indexFrameDistanceEdit);
	const QSignalBlocker precisionBlocker(m_positionPrecisionEdit);

	if (stricmp(config.m_blockCompressionFormat.c_str(), "deflate") == 0)
		m_blockCompressionFormatCombo->setCurrentIndex(1);
	else if (stricmp(config.m_blockCompressionFormat.c_str(), "lz4hc") == 0)
		m_blockCompressionFormatCombo->setCurrentIndex(2);
	else
		m_blockCompressionFormatCombo->setCurrentIndex(0);

	const bool yUp = stricmp(config.m_upAxis.c_str(), "Y") == 0;
	m_yUpRadio->setChecked(yUp);
	m_zUpRadio->setChecked(!yUp);

	const bool zeroBased = stricmp(config.m_faceSetNumberingBase.c_str(), "0") == 0;
	m_faceSetNumberingBase0Radio->setChecked(zeroBased);
	m_faceSetNumberingBase1Radio->setChecked(!zeroBased);
	m_playbackFromMemoryCheckBox->setChecked(stricmp(config.m_playbackFromMemory.c_str(), "1") == 0);
	m_meshPredictionCheckBox->setChecked(stricmp(config.m_meshPrediction.c_str(), "1") == 0);
	m_useBFramesCheckBox->setChecked(stricmp(config.m_useBFrames.c_str(), "1") == 0);
	m_indexFrameDistanceEdit->setText(QString::number(config.m_indexFrameDistance));
	m_positionPrecisionEdit->setText(QString::number(config.m_positionPrecision, 'g', 12));
}

void CAlembicCompileDialog::UpdateEnabledStates()
{
	const bool compressionEnabled = stricmp(m_config.m_blockCompressionFormat.c_str(), "store") != 0;
	m_meshPredictionCheckBox->setEnabled(compressionEnabled);
	m_useBFramesCheckBox->setEnabled(compressionEnabled);
	m_indexFrameDistanceEdit->setEnabled(compressionEnabled && stricmp(m_config.m_useBFrames.c_str(), "1") == 0);
}

void CAlembicCompileDialog::UpdatePresetSelection()
{
	const QSignalBlocker blocker(m_presetComboBox);
	for (uint i = 0; i < m_presets.size(); ++i)
	{
		if (m_presets[i] == m_config)
		{
			m_presetComboBox->setCurrentIndex(static_cast<int>(i));
			return;
		}
	}

	m_presetComboBox->setCurrentIndex(static_cast<int>(m_presets.size()));
}

const string& CAlembicCompileDialog::GetUpAxis() const
{
	return m_config.m_upAxis;
}

const string& CAlembicCompileDialog::GetPlaybackFromMemory() const
{
	return m_config.m_playbackFromMemory;
}

const string& CAlembicCompileDialog::GetBlockCompressionFormat() const
{
	return m_config.m_blockCompressionFormat;
}

const string& CAlembicCompileDialog::GetMeshPrediction() const
{
	return m_config.m_meshPrediction;
}

const string& CAlembicCompileDialog::GetUseBFrames() const
{
	return m_config.m_useBFrames;
}

const string& CAlembicCompileDialog::GetFaceSetNumberingBase() const
{
	return m_config.m_faceSetNumberingBase;
}

uint CAlembicCompileDialog::GetIndexFrameDistance() const
{
	return m_config.m_indexFrameDistance;
}

double CAlembicCompileDialog::GetPositionPrecision() const
{
	return m_config.m_positionPrecision;
}

void CAlembicCompileDialog::OnRadioYUp()
{
	m_config.m_upAxis = "Y";
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnRadioZUp()
{
	m_config.m_upAxis = "Z";
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnFaceSetNumberingBase0()
{
	m_config.m_faceSetNumberingBase = "0";
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnFaceSetNumberingBase1()
{
	m_config.m_faceSetNumberingBase = "1";
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnPlaybackFromMemory()
{
	m_config.m_playbackFromMemory = m_playbackFromMemoryCheckBox->isChecked() ? "1" : "0";
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnBlockCompressionSelected()
{
	m_config.m_blockCompressionFormat = m_blockCompressionFormatCombo->currentText().toUtf8().constData();
	UpdatePresetSelection();
	UpdateEnabledStates();
}

void CAlembicCompileDialog::OnMeshPredictionCheckBox()
{
	m_config.m_meshPrediction = m_meshPredictionCheckBox->isChecked() ? "1" : "0";
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnUseBFramesCheckBox()
{
	m_config.m_useBFrames = m_useBFramesCheckBox->isChecked() ? "1" : "0";
	UpdatePresetSelection();
	UpdateEnabledStates();
}

void CAlembicCompileDialog::OnIndexFrameDistanceChanged()
{
	m_config.m_indexFrameDistance = m_indexFrameDistanceEdit->text().toUInt();
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnPositionPrecisionChanged()
{
	m_config.m_positionPrecision = m_positionPrecisionEdit->text().toDouble();
	UpdatePresetSelection();
}

void CAlembicCompileDialog::OnPresetSelected()
{
	const int presetIndex = m_presetComboBox->currentIndex();
	if (presetIndex >= 0 && presetIndex < static_cast<int>(m_presets.size()))
	{
		m_config = m_presets[presetIndex];
		SetFromConfig(m_config);
	}

	UpdatePresetSelection();
	UpdateEnabledStates();
}

CAlembicCompileDialog::SConfig CAlembicCompileDialog::LoadConfig(const string& fileName, XmlNodeRef xml) const
{
	SConfig config;
	config.m_name = fileName;

	if (xml)
	{
		xml->getAttr("Name", config.m_name);
		xml->getAttr("BlockCompressionFormat", config.m_blockCompressionFormat);
		xml->getAttr("UpAxis", config.m_upAxis);
		xml->getAttr("PlaybackFromMemory", config.m_playbackFromMemory);
		xml->getAttr("MeshPrediction", config.m_meshPrediction);
		xml->getAttr("UseBFrames", config.m_useBFrames);
		xml->getAttr("FaceSetNumberingBase", config.m_faceSetNumberingBase);
		xml->getAttr("IndexFrameDistance", config.m_indexFrameDistance);
		xml->getAttr("PositionPrecision", config.m_positionPrecision);
	}

	return config;
}
