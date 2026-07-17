// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CrySystem/XML/IXml.h>

#include <QDialog>

#include <vector>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QRadioButton;

class CAlembicCompileDialog : public QDialog
{
public:
	explicit CAlembicCompileDialog(const XmlNodeRef config, QWidget* pParent = nullptr);

	const string& GetUpAxis() const;
	const string& GetPlaybackFromMemory() const;
	const string& GetBlockCompressionFormat() const;
	const string& GetMeshPrediction() const;
	const string& GetUseBFrames() const;
	const string& GetFaceSetNumberingBase() const;
	uint          GetIndexFrameDistance() const;
	double        GetPositionPrecision() const;

private:
	struct SConfig
	{
		SConfig()
			: m_upAxis("Y")
			, m_playbackFromMemory("0")
			, m_blockCompressionFormat("deflate")
			, m_meshPrediction("1")
			, m_useBFrames("1")
			, m_faceSetNumberingBase("1")
			, m_indexFrameDistance(10)
			, m_positionPrecision(1.0)
		{}

		bool operator==(const SConfig& other) const
		{
			return m_blockCompressionFormat == other.m_blockCompressionFormat
			       && m_upAxis == other.m_upAxis
			       && m_playbackFromMemory == other.m_playbackFromMemory
			       && m_meshPrediction == other.m_meshPrediction
			       && m_useBFrames == other.m_useBFrames
			       && m_faceSetNumberingBase == other.m_faceSetNumberingBase
			       && m_indexFrameDistance == other.m_indexFrameDistance
			       && m_positionPrecision == other.m_positionPrecision;
		}

		string m_name;
		string m_blockCompressionFormat;
		string m_upAxis;
		string m_playbackFromMemory;
		string m_meshPrediction;
		string m_useBFrames;
		string m_faceSetNumberingBase;
		uint   m_indexFrameDistance;
		double m_positionPrecision;
	};

	void    BuildUi();
	void    ConnectSignals();
	void    SetFromConfig(const SConfig& config);
	void    UpdateEnabledStates();
	void    UpdatePresetSelection();
	SConfig LoadConfig(const string& fileName, XmlNodeRef xml) const;

	void OnRadioYUp();
	void OnRadioZUp();
	void OnFaceSetNumberingBase0();
	void OnFaceSetNumberingBase1();
	void OnPlaybackFromMemory();
	void OnBlockCompressionSelected();
	void OnMeshPredictionCheckBox();
	void OnUseBFramesCheckBox();
	void OnIndexFrameDistanceChanged();
	void OnPositionPrecisionChanged();
	void OnPresetSelected();

	QComboBox*   m_presetComboBox;
	QComboBox*   m_blockCompressionFormatCombo;
	QRadioButton* m_yUpRadio;
	QRadioButton* m_zUpRadio;
	QRadioButton* m_faceSetNumberingBase0Radio;
	QRadioButton* m_faceSetNumberingBase1Radio;
	QCheckBox*   m_playbackFromMemoryCheckBox;
	QCheckBox*   m_meshPredictionCheckBox;
	QCheckBox*   m_useBFramesCheckBox;
	QLineEdit*   m_indexFrameDistanceEdit;
	QLineEdit*   m_positionPrecisionEdit;

	SConfig              m_config;
	std::vector<SConfig> m_presets;
};
