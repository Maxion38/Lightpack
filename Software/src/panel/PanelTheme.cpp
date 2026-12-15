/*
 * PanelTheme.cpp
 */

#include "PanelTheme.hpp"

#include <QFile>
#include <QHash>
#include <QImage>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QRegularExpression>
#include <QStyle>
#include <QStyleFactory>
#include <QtMath>

namespace PanelTheme
{

QString styleSheet()
{
	QFile file(QStringLiteral(":/panel/panel.qss"));
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
		return QString();
	return themed(QString::fromUtf8(file.readAll()));
}

namespace
{
	bool s_isLight = false;

	// Dark color -> light color
	const QHash<QRgb, QRgb> & lightColors()
	{
		static const QHash<QRgb, QRgb> table = {
			// surfaces
			{ 0xff1a1a1a, 0xffececec }, // navigation bar
			{ 0xff1f1f1f, 0xfff7f7f7 }, // body
			{ 0xff262626, 0xffffffff }, // controls, menus, dialogs
			{ 0xff292929, 0xffececec }, // title bar
			{ 0xff2b2b2b, 0xffffffff }, // buttons, tooltips
			{ 0xff303030, 0xfff0f0f0 }, // hovered control
			{ 0xff333333, 0xffebebeb }, // selected menu item, hovered button
			{ 0xff3c3c3c, 0xffdfdfdf },
			// lines
			{ 0xff343434, 0xffc8c8c8 }, // around the panel
			{ 0xff383838, 0xffd2d2d2 },
			{ 0xff3a3a3a, 0xffd6d6d6 },
			{ 0xff3d3d3d, 0xffc0c0c0 }, // scroll bar
			{ 0xff404040, 0xffd0d0d0 },
			{ 0xff444444, 0xffcccccc },
			{ 0xff4a4a4a, 0xffc4c4c4 }, // slider groove
			{ 0xff4f4f4f, 0xffdadada },
			{ 0xff555555, 0xffbdbdbd },
			{ 0xff5a5a5a, 0xff8c8c8c }, // focused field
			// texts and icons
			{ 0xff5c5c5c, 0xffadadad }, // disabled
			{ 0xff606060, 0xffa0a0a0 },
			{ 0xff6a6a6a, 0xffa0a0a0 },
			{ 0xff707070, 0xff9a9a9a },
			{ 0xff808080, 0xff909090 },
			{ 0xff8c8c8c, 0xff696969 }, // secondary
			{ 0xffa8a8a8, 0xff5c5c5c },
			{ 0xffb0b0b0, 0xff555555 },
			{ 0xffb8b8b8, 0xff555555 }, // icons
			{ 0xffbdbdbd, 0xff6a6a6a }, // radio button ring
			{ 0xffc8c8c8, 0xff4a4a4a }, // filled part of a slider
			{ 0xffd0d0d0, 0xff333333 },
			{ 0xffd4d4d4, 0xff3a3a3a }, // knobs, switches
			{ 0xffe4e4e4, 0xff1f1f1f }, // text
			{ 0xffececec, 0xff111111 },
			{ 0xfff0f0f0, 0xff1f1f1f },
			{ 0xffffffff, 0xff000000 },
			// colors
			{ 0xfff0a37a, 0xffb04a14 }, // warning
			{ 0xff8ab4f8, 0xff1a5fb4 }, // link
			{ 0xffa9b8d6, 0xff5b6b8f }, // moon
			{ 0xff4ade80, 0xff1e9e4a }, // running
		};
		return table;
	}
}

bool isLight()
{
	return s_isLight;
}

void setLight(bool isLight)
{
	s_isLight = isLight;
}

QColor themed(const QColor & darkColor)
{
	if (!s_isLight)
		return darkColor;
	const auto it = lightColors().constFind(darkColor.rgb());
	Q_ASSERT_X(it != lightColors().constEnd(), "PanelTheme::themed", "no light equivalent");
	return it == lightColors().constEnd() ? darkColor : QColor(it.value());
}

QString themed(const QString & css)
{
	if (!s_isLight)
		return css;
	static const QRegularExpression color(QStringLiteral("#[0-9a-fA-F]{6}"));
	QString result;
	qsizetype last = 0;
	auto matches = color.globalMatch(css);
	while (matches.hasNext()) {
		const auto match = matches.next();
		result += css.mid(last, match.capturedStart() - last) + themed(QColor(match.captured())).name();
		last = match.capturedEnd();
	}
	return result + css.mid(last);
}

QColor overlay(int alpha)
{
	return s_isLight ? QColor(0, 0, 0, alpha) : QColor(255, 255, 255, alpha);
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

	void paintIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color, bool isFilled);
}

void paintIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color)
{
	paintIcon(painter, icon, rect, color, false);
}

void paintFilledIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color)
{
	paintIcon(painter, icon, rect, color, true);
}

namespace
{
void paintIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color, bool isFilled)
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
	case Icon::Save: {
		// A floppy disk: cut corner, shutter on top, label below
		painter.drawPolygon(QPolygonF({ QPointF(4, 4), QPointF(16, 4), QPointF(20, 8), QPointF(20, 20), QPointF(4, 20) }));
		painter.drawPolyline(QPolygonF({ QPointF(8, 4), QPointF(8, 8.5), QPointF(14.5, 8.5), QPointF(14.5, 4) }));
		painter.drawPolyline(QPolygonF({ QPointF(7.5, 20), QPointF(7.5, 13.5), QPointF(16.5, 13.5), QPointF(16.5, 20) }));
		break;
	}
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
		if (isFilled)
			painter.setBrush(color);
		painter.drawRoundedRect(QRectF(3, 4, 18, 12.5), 1.6, 1.6);
		painter.drawLine(QPointF(12, 16.5), QPointF(12, 20));
		painter.drawLine(QPointF(8, 20), QPointF(16, 20));
		break;
	case Icon::Puzzle:
		if (isFilled)
			painter.setBrush(color);
		painter.drawPath(puzzlePath());
		break;
	case Icon::Sliders: {
		if (isFilled) {
			pen.setWidthF(2.8);
			painter.setPen(pen);
		}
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
	// The Windows style paints grey into the transparent corners
	static QStyle * const base = QStyleFactory::create(QStringLiteral("Fusion"));
	if (base)
		menu->setStyle(base);
}

void styleMenu(QMenu * menu)
{
	roundMenu(menu);
	menu->setStyleSheet(styleSheet() + QStringLiteral(
		"QMenu { font-family: \"Segoe UI Variable Text\", \"Segoe UI\"; font-size: 10pt; }"));
}

}
