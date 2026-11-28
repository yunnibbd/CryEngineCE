#pragma once

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWidget>

namespace EditorGameUI
{
class CCanvasCurveEditor final : public QWidget
{
public:
	CCanvasCurveEditor(const Vec4& curve, QWidget* parent)
		: QWidget(parent), m_first(curve.x, curve.y), m_second(curve.z, curve.w)
	{
		setMinimumSize(280, 200);
		setToolTip(tr("Drag the two handles to shape the interpolation to the next key."));
	}

	Vec4 Curve() const { return Vec4(float(m_first.x()), float(m_first.y()), float(m_second.x()), float(m_second.y())); }

protected:
	void paintEvent(QPaintEvent*) override
	{
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		const QRectF graph = Graph();
		painter.fillRect(rect(), palette().window());
		painter.fillRect(graph, palette().base());
		painter.setPen(palette().mid().color());
		for (int i = 0; i <= 4; ++i)
		{
			const double tick = i * 0.25;
			painter.drawLine(Map(QPointF(tick, 0)), Map(QPointF(tick, 1)));
			painter.drawLine(Map(QPointF(0, tick)), Map(QPointF(1, tick)));
		}
		painter.drawLine(Map(QPointF(0, 0)), Map(m_first));
		painter.drawLine(Map(QPointF(1, 1)), Map(m_second));
		QPainterPath curve(Map(QPointF(0, 0)));
		curve.cubicTo(Map(m_first), Map(m_second), Map(QPointF(1, 1)));
		painter.setPen(QPen(palette().highlight().color(), 2));
		painter.drawPath(curve);
		painter.setPen(Qt::NoPen);
		painter.setBrush(palette().highlight());
		painter.drawEllipse(Map(m_first), 5, 5);
		painter.drawEllipse(Map(m_second), 5, 5);
	}

	void mousePressEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton)
			return;
		const double first = (Map(m_first) - event->localPos()).manhattanLength();
		const double second = (Map(m_second) - event->localPos()).manhattanLength();
		if (qMin(first, second) <= 18)
			m_handle = first <= second ? &m_first : &m_second;
	}

	void mouseMoveEvent(QMouseEvent* event) override
	{
		if (!m_handle)
			return;
		const QRectF graph = Graph();
		const QPointF position = event->localPos();
		const double x = (position.x() - graph.left()) / graph.width();
		const double y = (graph.bottom() - position.y()) / graph.height();
		m_handle->setX(m_handle == &m_first ? qBound(0.0, x, m_second.x()) : qBound(m_first.x(), x, 1.0));
		m_handle->setY(qBound(0.0, y, 1.0));
		update();
	}

	void mouseReleaseEvent(QMouseEvent*) override { m_handle = nullptr; }

private:
	QRectF Graph() const { return QRectF(rect()).adjusted(14, 14, -14, -14); }
	QPointF Map(const QPointF& point) const
	{
		const QRectF rect = Graph();
		return QPointF(rect.left() + point.x() * rect.width(), rect.bottom() - point.y() * rect.height());
	}

	QPointF m_first;
	QPointF m_second;
	QPointF* m_handle = nullptr;
};
}
