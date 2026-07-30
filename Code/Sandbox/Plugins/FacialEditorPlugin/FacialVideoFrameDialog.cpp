// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "FacialVideoFrameDialog.h"

#include <QImage>
#include <QPainter>

CFacialVideoFrameDialog::CFacialVideoFrameDialog(QWidget* pParent)
	: QWidget(pParent)
	, m_pContext(nullptr)
	, m_width(0)
	, m_height(0)
	, m_bitsPerPixel(0)
{
	SetResolution(100, 100, 24);
}

void CFacialVideoFrameDialog::SetContext(CFacialEdContext* pContext)
{
	m_pContext = pContext;
}

void CFacialVideoFrameDialog::SetResolution(int width, int height, int bpp)
{
	if (width <= 0 || height <= 0 || (bpp != 24 && bpp != 32))
		return;
	if (width == m_width && height == m_height && bpp == m_bitsPerPixel)
		return;

	m_width = width;
	m_height = height;
	m_bitsPerPixel = bpp;
	m_pixelData.fill(0, GetPitch() * m_height);
	update();
}

void* CFacialVideoFrameDialog::GetBits()
{
	return m_pixelData.data();
}

int CFacialVideoFrameDialog::GetPitch() const
{
	return m_width * (m_bitsPerPixel / 8);
}

void CFacialVideoFrameDialog::paintEvent(QPaintEvent* pEvent)
{
	Q_UNUSED(pEvent);
	QPainter painter(this);
	painter.fillRect(rect(), Qt::black);
	if (m_pixelData.isEmpty())
		return;

	QImage image;
	if (m_bitsPerPixel == 24)
	{
		const QImage bgrImage(reinterpret_cast<const uchar*>(m_pixelData.constData()), m_width, m_height, GetPitch(), QImage::Format_RGB888);
		image = bgrImage.rgbSwapped();
	}
	else
	{
		image = QImage(reinterpret_cast<const uchar*>(m_pixelData.constData()), m_width, m_height, GetPitch(), QImage::Format_ARGB32);
	}

	const QSize scaledSize = image.size().scaled(size(), Qt::KeepAspectRatio);
	const QRect target(QPoint((width() - scaledSize.width()) / 2, (height() - scaledSize.height()) / 2), scaledSize);
	painter.drawImage(target, image);
}
