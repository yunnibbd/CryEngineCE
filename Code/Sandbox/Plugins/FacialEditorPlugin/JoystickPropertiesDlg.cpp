// Copyright 2007-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "JoystickPropertiesDlg.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

CJoystickPropertiesDlg::CJoystickPropertiesDlg(QWidget* pParent)
	: CEditorDialog(QStringLiteral("FacialJoystickProperties"), pParent)
{
	m_names[0] = m_names[1] = "<UNSET>";
	m_scales[0] = m_scales[1] = 1.0f;
	m_flippeds[0] = m_flippeds[1] = false;
	m_offsets[0] = m_offsets[1] = 0.0f;
	m_enableds[0] = m_enableds[1] = true;

	setWindowTitle(tr("Joystick Properties"));

	auto* pChannels = new QGroupBox(tr("Channels"), this);
	auto* pChannelsLayout = new QGridLayout(pChannels);
	auto* pVideo = new QGroupBox(tr("Video Import Settings"), this);
	auto* pVideoLayout = new QGridLayout(pVideo);
	const char* axisNames[] = { "X", "Y" };

	for (int axis = 0; axis < 2; ++axis)
	{
		m_nameEdits[axis] = new QLineEdit(this);
		m_nameEdits[axis]->setReadOnly(true);
		m_flippedButtons[axis] = new QCheckBox(tr("Flipped"), this);
		m_scaleEdits[axis] = new QDoubleSpinBox(this);
		m_offsetEdits[axis] = new QDoubleSpinBox(this);
		for (QDoubleSpinBox* pSpinBox : { m_scaleEdits[axis], m_offsetEdits[axis] })
		{
			pSpinBox->setRange(-1.0e10, 1.0e10);
			pSpinBox->setDecimals(6);
		}

		pChannelsLayout->addWidget(new QLabel(tr("%1 Channel:").arg(axisNames[axis]), this), axis, 0);
		pChannelsLayout->addWidget(m_nameEdits[axis], axis, 1);
		pChannelsLayout->addWidget(m_flippedButtons[axis], axis, 2);
		pVideoLayout->addWidget(new QLabel(tr("%1 Scale:").arg(axisNames[axis]), this), axis, 0);
		pVideoLayout->addWidget(m_scaleEdits[axis], axis, 1);
		pVideoLayout->addWidget(new QLabel(tr("Offset:"), this), axis, 2);
		pVideoLayout->addWidget(m_offsetEdits[axis], axis, 3);
	}

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout;
	pLayout->addWidget(pChannels);
	pLayout->addWidget(pVideo);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(pButtons, &QDialogButtonBox::accepted, this, [this]()
	{
		StoreValues();
		accept();
	});
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	resize(560, 260);
}

int CJoystickPropertiesDlg::DoModal()
{
	LoadValues();
	return exec() == QDialog::Accepted ? IDOK : IDCANCEL;
}

void CJoystickPropertiesDlg::LoadValues()
{
	for (int axis = 0; axis < 2; ++axis)
	{
		m_nameEdits[axis]->setText(QString::fromLocal8Bit(m_names[axis].c_str()));
		m_flippedButtons[axis]->setChecked(m_flippeds[axis]);
		m_scaleEdits[axis]->setValue(m_scales[axis]);
		m_offsetEdits[axis]->setValue(m_offsets[axis]);
		m_nameEdits[axis]->setEnabled(m_enableds[axis]);
		m_flippedButtons[axis]->setEnabled(m_enableds[axis]);
		m_scaleEdits[axis]->setEnabled(m_enableds[axis]);
		m_offsetEdits[axis]->setEnabled(m_enableds[axis]);
	}
}

void CJoystickPropertiesDlg::StoreValues()
{
	for (int axis = 0; axis < 2; ++axis)
	{
		m_names[axis] = m_nameEdits[axis]->text().toLocal8Bit().constData();
		m_flippeds[axis] = m_flippedButtons[axis]->isChecked();
		m_scales[axis] = float(m_scaleEdits[axis]->value());
		m_offsets[axis] = float(m_offsetEdits[axis]->value());
	}
}

void CJoystickPropertiesDlg::SetChannelName(int axis, const string& channelName)
{
	m_names[axis] = channelName;
}

void CJoystickPropertiesDlg::SetChannelFlipped(int axis, bool flipped)
{
	m_flippeds[axis] = flipped;
}

bool CJoystickPropertiesDlg::GetChannelFlipped(int axis) const
{
	return m_flippeds[axis];
}

void CJoystickPropertiesDlg::SetVideoScale(int axis, float offset)
{
	m_scales[axis] = offset;
}

float CJoystickPropertiesDlg::GetVideoScale(int axis) const
{
	return m_scales[axis];
}

void CJoystickPropertiesDlg::SetVideoOffset(int axis, float offset)
{
	m_offsets[axis] = offset;
}

float CJoystickPropertiesDlg::GetVideoOffset(int axis) const
{
	return m_offsets[axis];
}

void CJoystickPropertiesDlg::SetChannelEnabled(int axis, bool enabled)
{
	m_enableds[axis] = enabled;
}
