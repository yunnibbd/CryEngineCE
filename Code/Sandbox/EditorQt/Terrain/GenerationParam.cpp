// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "GenerationParam.h"

#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>

namespace
{
struct SSliderDefinition
{
	const char* label;
	int         minimum;
	int         maximum;
	int         value;
};
}

CGenerationParam::CGenerationParam(const STerrainGenerationParameters& parameters, QWidget* pParent)
	: QDialog(pParent)
	, m_parameters(parameters)
	, m_sliders{}
	, m_valueLabels{}
{
	setWindowTitle(tr("Generation"));
	resize(560, 330);

	const std::array<SSliderDefinition, eParameter_Count> definitions = {{
		{ "Detail (Passes)", 1, 10, parameters.passes },
		{ "Feature Size (Frequency)", 11, 100, static_cast<int>(parameters.frequency * 10.0f) },
		{ "Bumpiness / Noise (Fade)", 1, 20, static_cast<int>(parameters.fade * 10.0f) },
		{ "Variation (Random Base)", 0, 32, parameters.random },
		{ "Blurring (Blur Passes)", 0, 3, parameters.blur },
		{ "Cover (Exp. Subtract)", 0, 255, parameters.cover },
		{ "Sharpness (Exp. Base)", 990, 999, static_cast<int>(parameters.sharpness * 1000.0f) },
		{ "Sharpness (Freq. Step)", 10, 25, static_cast<int>(parameters.frequencyStep * 10.0f) },
	}};

	auto* pGridLayout = new QGridLayout;
	for (int i = 0; i < eParameter_Count; ++i)
	{
		const SSliderDefinition& definition = definitions[i];
		m_sliders[i] = new QSlider(Qt::Horizontal, this);
		m_sliders[i]->setRange(definition.minimum, definition.maximum);
		m_sliders[i]->setValue(definition.value);
		m_valueLabels[i] = new QLabel(this);
		m_valueLabels[i]->setMinimumWidth(55);
		m_valueLabels[i]->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

		pGridLayout->addWidget(new QLabel(tr(definition.label), this), i, 0);
		pGridLayout->addWidget(m_sliders[i], i, 1);
		pGridLayout->addWidget(m_valueLabels[i], i, 2);
		connect(m_sliders[i], &QSlider::valueChanged, this,
			[this](int) { UpdateValueLabels(); });
	}
	pGridLayout->setColumnStretch(1, 1);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addLayout(pGridLayout);
	pMainLayout->addStretch();
	pMainLayout->addWidget(pButtons);

	connect(pButtons, &QDialogButtonBox::accepted, this, &CGenerationParam::ApplyAndAccept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	UpdateValueLabels();
}

void CGenerationParam::UpdateValueLabels()
{
	m_valueLabels[eParameter_Passes]->setText(QString::number(m_sliders[eParameter_Passes]->value()));
	m_valueLabels[eParameter_Frequency]->setText(QString::number(m_sliders[eParameter_Frequency]->value() / 10.0f, 'f', 1));
	m_valueLabels[eParameter_Fade]->setText(QString::number(m_sliders[eParameter_Fade]->value() / 10.0f, 'f', 1));
	m_valueLabels[eParameter_Random]->setText(QString::number(m_sliders[eParameter_Random]->value()));
	m_valueLabels[eParameter_Blur]->setText(QString::number(m_sliders[eParameter_Blur]->value()));
	m_valueLabels[eParameter_Cover]->setText(QString::number(m_sliders[eParameter_Cover]->value()));
	m_valueLabels[eParameter_Sharpness]->setText(QString::number(m_sliders[eParameter_Sharpness]->value() / 1000.0f, 'f', 3));
	m_valueLabels[eParameter_FrequencyStep]->setText(QString::number(m_sliders[eParameter_FrequencyStep]->value() / 10.0f, 'f', 1));
}

void CGenerationParam::ApplyAndAccept()
{
	m_parameters.passes = m_sliders[eParameter_Passes]->value();
	m_parameters.frequency = m_sliders[eParameter_Frequency]->value() / 10.0f;
	m_parameters.fade = m_sliders[eParameter_Fade]->value() / 10.0f;
	m_parameters.random = m_sliders[eParameter_Random]->value();
	m_parameters.blur = m_sliders[eParameter_Blur]->value();
	m_parameters.cover = m_sliders[eParameter_Cover]->value();
	m_parameters.sharpness = m_sliders[eParameter_Sharpness]->value() / 1000.0f;
	m_parameters.frequencyStep = m_sliders[eParameter_FrequencyStep]->value() / 10.0f;
	accept();
}
