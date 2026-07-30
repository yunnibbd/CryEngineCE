// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QByteArray>
#include <QWidget>

class CFacialEdContext;
class QPaintEvent;

class CFacialVideoFrameDialog : public QWidget
{
public:
	explicit CFacialVideoFrameDialog(QWidget* pParent = nullptr);

	void  SetContext(CFacialEdContext* pContext);
	void  SetResolution(int width, int height, int bpp);
	void* GetBits();
	int   GetPitch() const;

protected:
	void paintEvent(QPaintEvent* pEvent) override;

private:
	CFacialEdContext* m_pContext;
	QByteArray        m_pixelData;
	int               m_width;
	int               m_height;
	int               m_bitsPerPixel;
};
