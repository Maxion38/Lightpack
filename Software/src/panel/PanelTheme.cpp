/*
 * PanelTheme.cpp
 */

#include "PanelTheme.hpp"

#include <QFile>
#include <QImage>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QtMath>

namespace PanelTheme
{

QString styleSheet()
{
	QFile file(QStringLiteral(":/panel/panel.qss"));
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
		return QString();
	return QString::fromUtf8(file.readAll());
}

namespace
{
	// All icons are designed on a 24x24 grid.
	QPainterPath gearPath()
	{
		QPainterPath body;
		body.addEllipse(QPointF(12, 12), 7.0, 7.0);
		for (int i = 0; i < 8; ++i) {
			QPainterPath tooth;
			tooth.addRoundedRect(QRectF(10.2, 1.8, 3.6, 5.0), 0.8, 0.8);
			QTransform t;
			t.translate(12, 12);
			t.rotate(i * 45.0);
			t.translate(-12, -12);
			body = body.united(t.map(tooth));
		}
		QPainterPath hole;
		hole.addEllipse(QPointF(12, 12), 3.0, 3.0);
		return body.subtracted(hole);
	}

	QPainterPath puzzlePath()
	{
		// a jigsaw piece: knobs on top and right, notches on left and bottom
		QPainterPath piece;
		piece.addRoundedRect(QRectF(4, 7, 13, 13), 1.5, 1.5);
		QPainterPath knobTop;
		knobTop.addEllipse(QPointF(10.5, 5.2), 2.3, 2.3);
		QPainterPath knobRight;
		knobRight.addEllipse(QPointF(18.8, 13.5), 2.3, 2.3);
		QPainterPath notchLeft;
		notchLeft.addEllipse(QPointF(4, 13.5), 2.1, 2.1);
		QPainterPath notchBottom;
		notchBottom.addEllipse(QPointF(10.5, 20), 2.1, 2.1);
		return piece.united(knobTop).united(knobRight).subtracted(notchLeft).subtracted(notchBottom);
	}
}

namespace
{
	// The tray icon's sun and moon, in another color
	void drawShape(QPainter & painter, const QString & file, const QRectF & rect, const QColor & color)
	{
		const QSize size = painter.deviceTransform().mapRect(rect).size().toSize();
		if (size.isEmpty())
			return;
		QImage image = QImage(file).convertToFormat(QImage::Format_ARGB32_Premultiplied)
			.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
		QPainter tint(&image);
		tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
		tint.fillRect(image.rect(), color);
		tint.end();
		painter.setRenderHint(QPainter::SmoothPixmapTransform);
		painter.drawImage(rect, image);
	}
}

void paintIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color)
{
	painter.save();
	painter.setRenderHint(QPainter::Antialiasing);
	painter.translate(rect.topLeft());
	painter.scale(rect.width() / 24.0, rect.height() / 24.0);

	QPen pen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
	painter.setPen(pen);
	painter.setBrush(Qt::NoBrush);

	switch (icon) {
	case Icon::Sun:
		drawShape(painter, QStringLiteral(":/icons/on.png"), QRectF(1.5, 1.5, 21, 21), color);
		break;
	case Icon::Moon:
		drawShape(painter, QStringLiteral(":/icons/off.png"), QRectF(2.5, 2.5, 19, 19), color);
		break;
	case Icon::Undo: {
		QPainterPath arrow;
		arrow.moveTo(5, 9);
		arrow.lineTo(14.5, 9);
		arrow.arcTo(QRectF(9.5, 9, 10, 10), 90, -180);
		arrow.lineTo(8.5, 19);
		painter.drawPath(arrow);
		painter.drawPolyline(QPolygonF({ QPointF(9, 5), QPointF(5, 9), QPointF(9, 13) }));
		break;
	}
	case Icon::Sparkle: {
		// A large four-pointed star and a small one: "ambiance"
		auto star = [](QPointF c, double r) {
			QPainterPath path;
			const double w = r * 0.28;
			path.moveTo(c.x(), c.y() - r);
			path.quadTo(c.x() + w * 0.35, c.y() - w * 0.35, c.x() + r, c.y());
			path.quadTo(c.x() + w * 0.35, c.y() + w * 0.35, c.x(), c.y() + r);
			path.quadTo(c.x() - w * 0.35, c.y() + w * 0.35, c.x() - r, c.y());
			path.quadTo(c.x() - w * 0.35, c.y() - w * 0.35, c.x(), c.y() - r);
			return path;
		};
		painter.setPen(Qt::NoPen);
		painter.setBrush(color);
		painter.drawPath(star(QPointF(10.5, 13), 8));
		painter.drawPath(star(QPointF(18.5, 5.5), 3.6));
		break;
	}
	case Icon::ChevronDown:
		painter.drawPolyline(QPolygonF({ QPointF(7, 10), QPointF(12, 15), QPointF(17, 10) }));
		break;
	case Icon::Gear:
		painter.setPen(Qt::NoPen);
		painter.setBrush(color);
		painter.drawPath(gearPath());
		break;
	case Icon::Close:
		painter.drawLine(QPointF(6.5, 6.5), QPointF(17.5, 17.5));
		painter.drawLine(QPointF(17.5, 6.5), QPointF(6.5, 17.5));
		break;
	case Icon::Monitor:
		painter.drawRoundedRect(QRectF(3, 4, 18, 12.5), 1.6, 1.6);
		painter.drawLine(QPointF(12, 16.5), QPointF(12, 20));
		painter.drawLine(QPointF(8, 20), QPointF(16, 20));
		break;
	case Icon::Puzzle:
		painter.drawPath(puzzlePath());
		break;
	case Icon::Sliders: {
		const double ys[3] = { 6, 12, 18 };
		const double xs[3] = { 15, 8, 13 };
		for (int i = 0; i < 3; ++i) {
			painter.drawLine(QPointF(4, ys[i]), QPointF(20, ys[i]));
			painter.drawLine(QPointF(xs[i], ys[i] - 2.8), QPointF(xs[i], ys[i] + 2.8));
		}
		break;
	}
	case Icon::Lamp:
		painter.drawPolygon(QPolygonF({ QPointF(8.5, 3.5), QPointF(15.5, 3.5), QPointF(17.5, 10), QPointF(6.5, 10) }));
		painter.drawLine(QPointF(12, 10), QPointF(12, 19.5));
		painter.drawLine(QPointF(8.5, 20), QPointF(15.5, 20));
		break;
	case Icon::SoundWave: {
		const double heights[7] = { 3, 7, 11, 15, 11, 7, 3 };
		for (int i = 0; i < 7; ++i) {
			const double x = 4 + i * 2.67;
			painter.drawLine(QPointF(x, 13 - heights[i] / 2), QPointF(x, 13 + heights[i] / 2));
		}
		break;
	}
	case Icon::Plus:
		painter.drawLine(QPointF(12, 5.5), QPointF(12, 18.5));
		painter.drawLine(QPointF(5.5, 12), QPointF(18.5, 12));
		break;
	case Icon::Layers:
		painter.drawPolygon(QPolygonF({ QPointF(12, 4), QPointF(20.5, 8.7), QPointF(12, 13.4), QPointF(3.5, 8.7) }));
		painter.drawPolyline(QPolygonF({ QPointF(3.5, 12.5), QPointF(12, 17.2), QPointF(20.5, 12.5) }));
		painter.drawPolyline(QPolygonF({ QPointF(3.5, 16.3), QPointF(12, 21), QPointF(20.5, 16.3) }));
		break;
	}
	painter.restore();
}

QIcon makeIcon(Icon icon, int size, const QColor & normal, const QColor & active)
{
	QIcon result;
	for (const qreal dpr : { 1.0, 2.0 }) {
		for (const QIcon::Mode mode : { QIcon::Normal, QIcon::Active, QIcon::Selected }) {
			QPixmap pixmap(QSize(size, size) * dpr);
			pixmap.setDevicePixelRatio(dpr);
			pixmap.fill(Qt::transparent);
			QPainter painter(&pixmap);
			paintIcon(painter, icon, QRectF(0, 0, size, size), mode == QIcon::Normal ? normal : active);
			painter.end();
			result.addPixmap(pixmap, mode, QIcon::Off);
			result.addPixmap(pixmap, mode, QIcon::On);
		}
	}
	return result;
}

void roundMenu(QMenu * menu)
{
	menu->setWindowFlags(menu->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
	menu->setAttribute(Qt::WA_TranslucentBackground);
}

void styleMenu(QMenu * menu)
{
	roundMenu(menu);
	menu->setStyleSheet(styleSheet() + QStringLiteral(
		"QMenu { font-family: \"Segoe UI Variable Text\", \"Segoe UI\"; font-size: 10pt; }"));
}

}
