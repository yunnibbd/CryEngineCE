// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QDialog>

#include <array>

class QLabel;
class QSlider;

struct STerrainGenerationParameters
{
	int   passes = 8;
	float frequency = 7.0f;
	float frequencyStep = 2.0f;
	float fade = 0.4f;
	int   cover = 0;
	int   random = 1;
	float sharpness = 0.999f;
	int   blur = 0;
};

class CGenerationParam : public QDialog
{
public:
	explicit CGenerationParam(const STerrainGenerationParameters& parameters, QWidget* pParent = nullptr);

	const STerrainGenerationParameters& GetParameters() const { return m_parameters; }

private:
	enum EParameter
	{
		eParameter_Passes,
		eParameter_Frequency,
		eParameter_Fade,
		eParameter_Random,
		eParameter_Blur,
		eParameter_Cover,
		eParameter_Sharpness,
		eParameter_FrequencyStep,
		eParameter_Count
	};

	void UpdateValueLabels();
	void ApplyAndAccept();

	STerrainGenerationParameters                 m_parameters;
	std::array<QSlider*, eParameter_Count>       m_sliders;
	std::array<QLabel*, eParameter_Count>        m_valueLabels;
};
