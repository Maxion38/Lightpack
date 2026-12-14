/*
 * PanelWidgets.cpp
 */

#include "PanelWidgets.hpp"

#include <QEnterEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace Panel
{
using namespace PanelTheme;

namespace
{
	constexpr int SwitchWidth = 30;
	constexpr int SwitchHeight = 17;
	constexpr int SwitchTextGap = 18;
}

// ---------------------------------------------------------------- ToggleSwitch

ToggleSwitch::ToggleSwitch(const QString & text, QWidget * parent)
	: QAbstractButton(parent)
{
	setCheckable(true);
	setText(text);
	setCursor(Qt::PointingHandCursor);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QSize ToggleSwitch::sizeHint() const
{
	const int textWidth = text().isEmpty() ? 0 : SwitchTextGap + fontMetrics().horizontalAdvance(text());
	return QSize(SwitchWidth + textWidth + 2, qMax(SwitchHeight + 6, fontMetrics().height() + 6));
}

bool ToggleSwitch::hitButton(const QPoint & pos) const
{
	return rect().contains(pos);
}

void ToggleSwitch::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);

	const QRectF track(1, (height() - SwitchHeight) / 2.0, SwitchWidth, SwitchHeight);
	const double radius = SwitchHeight / 2.0;
	const QColor accent = isEnabled() ? knob() : textDisabled();
	const double knobRadius = SwitchHeight / 2.0 - 4.0;

	if (isChecked()) {
		p.setPen(Qt::NoPen);
		p.setBrush(accent);
		p.drawRoundedRect(track, radius, radius);
		p.setBrush(body());
		p.drawEllipse(QPointF(track.right() - radius, track.center().y()), knobRadius, knobRadius);
	} else {
		p.setPen(QPen(accent, 1.5));
		p.setBrush(Qt::NoBrush);
		p.drawRoundedRect(track.adjusted(0.75, 0.75, -0.75, -0.75), radius - 0.75, radius - 0.75);
		p.setPen(Qt::NoPen);
		p.setBrush(accent);
		p.drawEllipse(QPointF(track.left() + radius, track.center().y()), knobRadius, knobRadius);
	}

	if (!text().isEmpty()) {
		p.setPen(isEnabled() ? PanelTheme::text() : textDisabled());
		const QRect textRect(SwitchWidth + SwitchTextGap, 0, width() - SwitchWidth - SwitchTextGap, height());
		p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text());
	}
}

// --------------------------------------------------------------- SectionHeader

SectionHeader::SectionHeader(const QString & text, QWidget * parent)
	: QWidget(parent), m_text(text)
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SectionHeader::setText(const QString & text)
{
	m_text = text;
	update();
}

QSize SectionHeader::sizeHint() const
{
	return QSize(200, fontMetrics().height() + 8);
}

void SectionHeader::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	const int textWidth = fontMetrics().horizontalAdvance(m_text);
	const int gap = 28;
	const int y = height() / 2;
	const int textLeft = (width() - textWidth) / 2;

	p.setPen(QPen(line(), 1));
	p.drawLine(0, y, textLeft - gap, y);
	p.drawLine(textLeft + textWidth + gap, y, width(), y);

	p.setPen(PanelTheme::text());
	p.drawText(rect(), Qt::AlignCenter, m_text);
}

// ------------------------------------------------------------------ IconButton

IconButton::IconButton(PanelTheme::Icon icon, int iconSize, QWidget * parent)
	: QAbstractButton(parent), m_icon(icon), m_iconSize(iconSize), m_color(PanelTheme::icon())
{
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
}

QSize IconButton::sizeHint() const
{
	return QSize(m_iconSize + 14, m_iconSize + 14);
}

void IconButton::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	if (m_hovered || isDown()) {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(255, 255, 255, isDown() ? 26 : 14));
		p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 6, 6);
	}
	const QRectF iconRect((width() - m_iconSize) / 2.0, (height() - m_iconSize) / 2.0, m_iconSize, m_iconSize);
	QColor color = m_color;
	if (m_hovered && m_color == PanelTheme::icon())
		color = iconActive();
	paintIcon(p, m_icon, iconRect, color);
}

void IconButton::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void IconButton::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

void IconButton::wheelEvent(QWheelEvent * event)
{
	const int steps = event->angleDelta().y() / 120;
	if (steps != 0) {
		emit wheelSteps(steps);
		event->accept();
		return;
	}
	QAbstractButton::wheelEvent(event);
}

// ---------------------------------------------------------------- NavTabButton

NavTabButton::NavTabButton(PanelTheme::Icon icon, const QString & toolTip, QWidget * parent)
	: QAbstractButton(parent), m_icon(icon)
{
	setCheckable(true);
	setAutoExclusive(true);
	setToolTip(toolTip);
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
}

QSize NavTabButton::sizeHint() const
{
	return QSize(64, NavBarHeight);
}

void NavTabButton::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	constexpr int iconSize = 26;
	const QRectF iconRect((width() - iconSize) / 2.0, (height() - iconSize) / 2.0 - 4, iconSize, iconSize);
	const QColor color = isChecked() ? iconActive() : (m_hovered ? QColor(0xd0, 0xd0, 0xd0) : PanelTheme::icon());
	paintIcon(p, m_icon, iconRect, color);

	if (isChecked()) {
		const QRectF bar((width() - 44) / 2.0, iconRect.bottom() + 9, 44, 2.5);
		p.setPen(Qt::NoPen);
		p.setBrush(iconActive());
		p.drawRoundedRect(bar, 1.25, 1.25);
	}
}

void NavTabButton::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void NavTabButton::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

// ------------------------------------------------------------------ PillButton

PillButton::PillButton(QWidget * parent)
	: QAbstractButton(parent)
{
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
}

QSize PillButton::sizeHint() const
{
	return QSize(264, 46);
}

void PillButton::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
	const double radius = r.height() / 2.0;
	p.setPen(QPen(QColor(0x40, 0x40, 0x40), 1));
	p.setBrush(m_hovered || isDown() ? controlHover() : control());
	p.drawRoundedRect(r, radius, radius);

	// icon + text centered together, chevron on the right
	constexpr int iconSize = 20;
	constexpr int iconGap = 18;
	QFont f = font();
	f.setPointSizeF(f.pointSizeF() + 0.5);
	p.setFont(f);
	const int textWidth = QFontMetrics(f).horizontalAdvance(text());
	const double groupWidth = iconSize + iconGap + textWidth;
	const double left = (width() - groupWidth) / 2.0 - 6;
	paintIcon(p, m_icon, QRectF(left, (height() - iconSize) / 2.0, iconSize, iconSize), PanelTheme::icon());
	p.setPen(PanelTheme::text());
	p.drawText(QRectF(left + iconSize + iconGap, 0, textWidth + 4, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
	paintIcon(p, Icon::ChevronDown, QRectF(width() - 38, (height() - 18) / 2.0 + 1, 18, 18), PanelTheme::icon());
}

void PillButton::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void PillButton::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

// -------------------------------------------------------------- TextDropButton

TextDropButton::TextDropButton(QWidget * parent)
	: QAbstractButton(parent)
{
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
	setObjectName(QStringLiteral("textDropButton"));
}

QSize TextDropButton::sizeHint() const
{
	return QSize(fontMetrics().horizontalAdvance(text()) + 34, 28);
}

void TextDropButton::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	if (m_hovered || isDown()) {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(255, 255, 255, 14));
		p.drawRoundedRect(QRectF(rect()).adjusted(0, 2, 0, -2), 6, 6);
	}
	const QColor color = m_hovered ? PanelTheme::text() : textSecondary();
	p.setPen(color);
	const int textWidth = fontMetrics().horizontalAdvance(text());
	p.drawText(QRect(8, 0, textWidth + 2, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
	paintIcon(p, Icon::ChevronDown, QRectF(8 + textWidth + 6, (height() - 14) / 2.0 + 1, 14, 14), color);
}

void TextDropButton::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void TextDropButton::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

// ------------------------------------------------------------------- SliderRow

SliderRow::SliderRow(const QString & title, int min, int max, QWidget * parent)
	: QWidget(parent)
{
	auto * layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);

	m_title = new QLabel(title, this);
	layout->addWidget(m_title);

	auto * row = new QHBoxLayout();
	row->setSpacing(10);
	m_slider = new QSlider(Qt::Horizontal, this);
	m_slider->setRange(min, max);
	m_slider->setCursor(Qt::PointingHandCursor);
	m_value = new QLabel(this);
	m_value->setObjectName(QStringLiteral("sliderValue"));
	m_value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	m_value->setMinimumWidth(m_value->fontMetrics().horizontalAdvance(QStringLiteral("1000")));
	row->addWidget(m_slider, 1);
	row->addWidget(m_value);
	layout->addLayout(row);

	connect(m_slider, &QSlider::valueChanged, this, [this](int value) {
		updateValueLabel(value);
		emit valueChanged(value);
	});
	updateValueLabel(m_slider->value());
}

void SliderRow::setValue(int value)
{
	const QSignalBlocker blocker(m_slider);
	m_slider->setValue(value);
	updateValueLabel(m_slider->value());
}

void SliderRow::setValueFormatter(std::function<QString(int)> formatter)
{
	m_formatter = std::move(formatter);
	updateValueLabel(m_slider->value());
}

void SliderRow::setTitle(const QString & title)
{
	m_title->setText(title);
}

void SliderRow::updateValueLabel(int value)
{
	m_value->setText(m_formatter ? m_formatter(value) : QString::number(value));
}

// ------------------------------------------------------------- BrightnessPopup

BrightnessPopup::BrightnessPopup(QWidget * parent)
	: QFrame(parent, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
{
	setAttribute(Qt::WA_TranslucentBackground);
	setObjectName(QStringLiteral("brightnessPopup"));
	auto * layout = new QHBoxLayout(this);
	layout->setContentsMargins(12, 6, 14, 6);
	m_slider = new QSlider(Qt::Horizontal, this);
	m_slider->setRange(0, 100);
	m_slider->setFixedWidth(130);
	m_slider->setCursor(Qt::PointingHandCursor);
	m_slider->setToolTip(tr("Overall brightness"));
	layout->addWidget(m_slider);
	setFixedHeight(36);
	connect(m_slider, &QSlider::valueChanged, this, &BrightnessPopup::valueChanged);
}

void BrightnessPopup::setValue(int value)
{
	const QSignalBlocker blocker(m_slider);
	m_slider->setValue(value);
}

void BrightnessPopup::popupAt(const QPoint & globalLeftCenter)
{
	adjustSize();
	move(globalLeftCenter.x(), globalLeftCenter.y() - height() / 2);
	show();
	m_slider->setFocus();
}

void BrightnessPopup::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(QPen(border(), 1));
	p.setBrush(navBar());
	p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
}

}
