#pragma once

#include <QPainter>
#include <QWidget>

#include <cmath>

namespace EditorGameUI
{
class CCanvasRuler final : public QWidget
{
public:
	explicit CCanvasRuler(Qt::Orientation orientation, QWidget* parent)
		: QWidget(parent), m_orientation(orientation)
	{
		if (orientation == Qt::Horizontal)
			setFixedHeight(19);
		else
			setFixedWidth(36);
	}

	void SetRange(double origin, double pixelsPerUnit)
	{
		if (m_origin == origin && m_pixelsPerUnit == pixelsPerUnit)
			return;
		m_origin = origin;
		m_pixelsPerUnit = pixelsPerUnit;
		update();
	}

protected:
	void paintEvent(QPaintEvent*) override
	{
		QPainter painter(this);
		painter.fillRect(rect(), palette().window());
		if (m_pixelsPerUnit <= 0.0)
			return;
		const bool horizontal = m_orientation == Qt::Horizontal;
		const int length = horizontal ? width() : height();
		const double decade = std::pow(10.0, std::floor(std::log10(48.0 / m_pixelsPerUnit)));
		double interval = decade;
		for (double unit : { 1.0, 2.0, 5.0, 10.0 })
		{
			interval = unit * decade;
			if (interval * m_pixelsPerUnit >= 48)
				break;
		}
		const double start = interval * std::ceil(-m_origin / (m_pixelsPerUnit * interval));
		for (double value = start; ; value += interval)
		{
			const int pixel = qRound(m_origin + value * m_pixelsPerUnit);
			if (pixel >= length)
				break;
			painter.setPen(palette().mid().color());
			if (horizontal)
				painter.drawLine(pixel, height() - 6, pixel, height());
			else
				painter.drawLine(width() - 6, pixel, width(), pixel);
			painter.setPen(palette().windowText().color());
			const QString label = QString::number(value, 'g', 5);
			if (horizontal)
				painter.drawText(QRect(pixel + 3, 0, 48, height()), Qt::AlignLeft | Qt::AlignVCenter, label);
			else
				painter.drawText(QRect(0, pixel - 8, width() - 8, 16), Qt::AlignRight | Qt::AlignVCenter, label);
		}
	}

private:
	Qt::Orientation m_orientation;
	double m_origin = 0.0;
	double m_pixelsPerUnit = 0.0;
};
}
