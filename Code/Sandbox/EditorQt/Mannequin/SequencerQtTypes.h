// Copyright 2011-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QColor>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPoint>
#include <QRect>

struct SSequencerPoint
{
	int x = 0;
	int y = 0;

	SSequencerPoint() = default;
	SSequencerPoint(int xValue, int yValue)
		: x(xValue)
		, y(yValue)
	{}
	explicit SSequencerPoint(const QPoint& point)
		: x(point.x())
		, y(point.y())
	{}

	SSequencerPoint operator-(const SSequencerPoint& other) const { return { x - other.x, y - other.y }; }
	SSequencerPoint operator+(const SSequencerPoint& other) const { return { x + other.x, y + other.y }; }
	QPoint ToQPoint() const { return QPoint(x, y); }
};

struct SSequencerRect
{
	int left = 0;
	int top = 0;
	int right = 0;
	int bottom = 0;

	SSequencerRect() = default;
	SSequencerRect(int leftValue, int topValue, int rightValue, int bottomValue)
		: left(leftValue)
		, top(topValue)
		, right(rightValue)
		, bottom(bottomValue)
	{}
	explicit SSequencerRect(const QRect& rect)
		: left(rect.left())
		, top(rect.top())
		, right(rect.right() + 1)
		, bottom(rect.bottom() + 1)
	{}

	int Width() const { return right - left; }
	int Height() const { return bottom - top; }
	bool IsRectEmpty() const { return Width() <= 0 || Height() <= 0; }
	bool PtInRect(const SSequencerPoint& point) const
	{
		return point.x >= left && point.x < right && point.y >= top && point.y < bottom;
	}
	void NormalizeRect()
	{
		if (left > right)
			std::swap(left, right);
		if (top > bottom)
			std::swap(top, bottom);
	}
	void DeflateRect(int leftAmount, int topAmount, int rightAmount, int bottomAmount)
	{
		left += leftAmount;
		top += topAmount;
		right -= rightAmount;
		bottom -= bottomAmount;
	}
	void OffsetRect(const SSequencerPoint& offset)
	{
		left += offset.x;
		right += offset.x;
		top += offset.y;
		bottom += offset.y;
	}
	bool IntersectRect(const SSequencerRect& first, const SSequencerRect& second)
	{
		left = std::max(first.left, second.left);
		top = std::max(first.top, second.top);
		right = std::min(first.right, second.right);
		bottom = std::min(first.bottom, second.bottom);
		return !IsRectEmpty();
	}
	SSequencerRect& operator-=(const SSequencerPoint& offset)
	{
		OffsetRect({ -offset.x, -offset.y });
		return *this;
	}
	QRect ToQRect() const { return QRect(left, top, Width(), Height()); }
};

struct SSequencerPen
{
	SSequencerPen() = default;
	SSequencerPen(int style, int widthValue, const QColor& colorValue)
		: color(colorValue)
		, width(widthValue)
		, penStyle(style == 2 ? Qt::DotLine : Qt::SolidLine)
	{}

	QColor color = Qt::black;
	int width = 1;
	Qt::PenStyle penStyle = Qt::SolidLine;
};

class CSequencerCanvas
{
public:
	explicit CSequencerCanvas(QPainter& painter)
		: m_painter(painter)
	{
		m_savedPen.color = painter.pen().color();
		m_savedPen.width = painter.pen().width();
		m_savedPen.penStyle = painter.pen().style();
		m_savedFont = painter.font();
	}

	SSequencerPen* SelectObject(SSequencerPen* pen)
	{
		m_savedPen.color = m_painter.pen().color();
		m_savedPen.width = m_painter.pen().width();
		m_savedPen.penStyle = m_painter.pen().style();
		if (pen)
			m_painter.setPen(QPen(pen->color, pen->width, pen->penStyle));
		return &m_savedPen;
	}
	SSequencerPen* SelectObject(SSequencerPen& pen) { return SelectObject(&pen); }
	QFont* SelectObject(QFont* font)
	{
		m_savedFont = m_painter.font();
		if (font)
			m_painter.setFont(*font);
		return &m_savedFont;
	}
	QFont* SelectObject(QFont& font) { return SelectObject(&font); }
	void SelectObject(const QColor& brush) { m_painter.setBrush(brush); }

	void MoveTo(int x, int y) { m_lastPoint = QPoint(x, y); }
	void LineTo(int x, int y)
	{
		m_painter.drawLine(m_lastPoint, QPoint(x, y));
		m_lastPoint = QPoint(x, y);
	}
	void FillSolidRect(int x, int y, int width, int height, const QColor& color)
	{
		m_painter.fillRect(QRect(x, y, width, height), color);
	}
	void FillSolidRect(const SSequencerRect& rect, const QColor& color)
	{
		m_painter.fillRect(rect.ToQRect(), color);
	}
	void Rectangle(int left, int top, int right, int bottom)
	{
		m_painter.drawRect(QRect(left, top, right - left, bottom - top));
	}
	void SetTextColor(const QColor& color) { m_painter.setPen(color); }
	void SetBkMode(int) {}
	void TextOut(int x, int y, const char* text) { m_painter.drawText(QPoint(x, y + m_painter.fontMetrics().ascent()), QString::fromUtf8(text)); }
	void DrawText(const char* text, int length, const SSequencerRect& rect, unsigned int flags)
	{
		Qt::Alignment alignment = Qt::AlignVCenter;
		alignment |= (flags & 0x00000002) ? Qt::AlignRight : Qt::AlignLeft;
		QString value = QString::fromUtf8(text, length);
		if (flags & 0x00008000)
			value = m_painter.fontMetrics().elidedText(value, Qt::ElideRight, rect.Width());
		m_painter.drawText(rect.ToQRect(), alignment, value);
	}
	void GradientFill(const SSequencerRect& rect, const QColor& first, const QColor& second, bool horizontal = false)
	{
		QLinearGradient gradient;
		if (horizontal)
			gradient = QLinearGradient(rect.left, rect.top, rect.right, rect.top);
		else
			gradient = QLinearGradient(rect.left, rect.top, rect.left, rect.bottom);
		gradient.setColorAt(0.0, first);
		gradient.setColorAt(1.0, second);
		m_painter.fillRect(rect.ToQRect(), gradient);
	}
	void Triangle(const SSequencerPoint& first, const SSequencerPoint& second, const SSequencerPoint& third, const QColor& color)
	{
		m_painter.save();
		m_painter.setPen(color);
		m_painter.setBrush(color);
		m_painter.drawPolygon(QPolygon() << first.ToQPoint() << second.ToQPoint() << third.ToQPoint());
		m_painter.restore();
	}
	void Line(int x1, int y1, int x2, int y2, const QColor& color)
	{
		m_painter.save();
		m_painter.setPen(color);
		m_painter.drawLine(x1, y1, x2, y2);
		m_painter.restore();
	}
	QPainter& Painter() { return m_painter; }

private:
	QPainter& m_painter;
	QPoint m_lastPoint;
	SSequencerPen m_savedPen;
	QFont m_savedFont;
};
