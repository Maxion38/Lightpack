/*
 * PanelWidgets.cpp
 */

#include "PanelWidgets.hpp"

#include <QColorDialog>
#include <QEnterEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QScrollArea>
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
	: QAbstractButton(parent), m_icon(icon), m_iconSize(iconSize), m_color(&PanelTheme::icon)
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
		p.setBrush(PanelTheme::overlay(isDown() ? 26 : 14));
		p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 6, 6);
	}
	const QRectF iconRect((width() - m_iconSize) / 2.0, (height() - m_iconSize) / 2.0, m_iconSize, m_iconSize);
	QColor color = m_color();
	if (m_hovered && m_color == &PanelTheme::icon)
		color = iconActive();
	else if (m_hovered && m_color == &textSecondary)
		color = PanelTheme::text();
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
	const QColor color = isChecked() ? iconActive() : (m_hovered ? PanelTheme::grey(0xd0) : PanelTheme::icon());
	if (isChecked())
		paintFilledIcon(p, m_icon, iconRect, color);
	else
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
	p.setPen(QPen(PanelTheme::grey(0x40), 1));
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

// ----------------------------------------------------------------- RoundButton

RoundButton::RoundButton(PanelTheme::Icon icon, QWidget * parent)
	: QAbstractButton(parent), m_icon(icon)
{
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
}

QSize RoundButton::sizeHint() const
{
	return QSize(46, 46); // as high as the PillButton
}

void RoundButton::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(QPen(PanelTheme::grey(0x40), 1));
	p.setBrush(m_hovered || isDown() ? controlHover() : control());
	p.drawEllipse(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
	constexpr int iconSize = 20;
	paintIcon(p, m_icon, QRectF((width() - iconSize) / 2.0, (height() - iconSize) / 2.0, iconSize, iconSize),
			  m_hovered ? iconActive() : PanelTheme::icon());
}

void RoundButton::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void RoundButton::leaveEvent(QEvent * event)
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
	return QSize(fontMetrics().horizontalAdvance(text()) + 31, 28);
}

void TextDropButton::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	if (m_hovered || isDown()) {
		p.setPen(Qt::NoPen);
		p.setBrush(PanelTheme::overlay(14));
		p.drawRoundedRect(QRectF(rect()).adjusted(0, 2, 0, -2), 6, 6);
	}
	const QColor color = m_hovered ? PanelTheme::text() : textSecondary();
	p.setPen(color);
	const int textWidth = fontMetrics().horizontalAdvance(text());
	p.drawText(QRect(5, 0, textWidth + 2, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
	paintIcon(p, Icon::ChevronDown, QRectF(5 + textWidth + 6, (height() - 14) / 2.0 + 1, 14, 14), color);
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

namespace
{
	// In a scrolling page the wheel must scroll the page, never change a
	// setting that happens to be under the cursor.
	class PageSlider : public QSlider
	{
	public:
		using QSlider::QSlider;
	protected:
		void wheelEvent(QWheelEvent * event) override { event->ignore(); }
	};
}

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
	m_slider = new PageSlider(Qt::Horizontal, this);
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

// ----------------------------------------------------------------- RadioChoice

namespace
{
	constexpr int RadioSize = 16;
	constexpr int RadioTextGap = 18;
}

RadioChoice::RadioChoice(const QString & text, const QString & note, QWidget * parent)
	: QAbstractButton(parent), m_note(note)
{
	setText(text);
	setCheckable(true);
	setAutoExclusive(true);
	setCursor(Qt::PointingHandCursor);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QSize RadioChoice::sizeHint() const
{
	return QSize(RadioSize + RadioTextGap + fontMetrics().horizontalAdvance(text() + QStringLiteral(" · ") + m_note) + 4,
				 qMax(RadioSize, fontMetrics().height()) + 6);
}

bool RadioChoice::hitButton(const QPoint & pos) const
{
	return rect().contains(pos);
}

void RadioChoice::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QColor accent = isEnabled() ? knob() : textDisabled();
	const QPointF center(1 + RadioSize / 2.0, height() / 2.0);
	p.setPen(QPen(accent, 1.5));
	p.setBrush(Qt::NoBrush);
	p.drawEllipse(center, RadioSize / 2.0 - 0.75, RadioSize / 2.0 - 0.75);
	if (isChecked()) {
		p.setPen(Qt::NoPen);
		p.setBrush(accent);
		p.drawEllipse(center, 4.0, 4.0);
	}

	int x = RadioSize + RadioTextGap;
	p.setPen(isEnabled() ? PanelTheme::text() : textDisabled());
	p.drawText(QRect(x, 0, width() - x, height()), Qt::AlignVCenter | Qt::AlignLeft, text());
	if (!m_note.isEmpty()) {
		x += fontMetrics().horizontalAdvance(text());
		p.setPen(isEnabled() ? textSecondary() : textDisabled());
		p.drawText(QRect(x, 0, width() - x, height()), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral(" · ") + m_note);
	}
}

// -------------------------------------------------------------------- DropDown

DropDown::DropDown(QWidget * parent)
	: QAbstractButton(parent)
{
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
	connect(this, &QAbstractButton::clicked, this, &DropDown::showMenu);
}

void DropDown::setItems(const QList<Item> & items)
{
	const QVariant previous = currentData();
	m_items = items;
	m_current = -1;
	setCurrentData(previous);
	updateGeometry();
}

void DropDown::setCurrentData(const QVariant & data)
{
	m_current = -1;
	for (int i = 0; i < m_items.size(); ++i) {
		if (!m_items[i].separator && m_items[i].data == data) {
			m_current = i;
			break;
		}
	}
	update();
}

QVariant DropDown::currentData() const
{
	return m_current >= 0 ? m_items[m_current].data : QVariant();
}

QSize DropDown::sizeHint() const
{
	QFont small = font();
	small.setPointSizeF(font().pointSizeF() - 2);
	int widest = 0;
	for (const Item & item : m_items) {
		const int w = fontMetrics().horizontalAdvance(item.text)
			+ (item.note.isEmpty() ? 0 : QFontMetrics(small).horizontalAdvance(QStringLiteral(" · ") + item.note));
		widest = qMax(widest, w);
	}
	return QSize(qMax(120, widest + 56), 30);
}

void DropDown::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
	p.setPen(QPen(PanelTheme::grey(0x40), 1));
	p.setBrush(m_hovered && isEnabled() ? controlHover() : control());
	p.drawRoundedRect(r, 9, 9);

	const QColor textColor = isEnabled() ? PanelTheme::text() : textDisabled();
	const QColor noteColor = isEnabled() ? textSecondary() : textDisabled();
	paintIcon(p, Icon::ChevronDown, QRectF(width() - 24, (height() - 14) / 2.0 + 1, 14, 14), noteColor);

	if (m_current < 0)
		return;
	const Item & item = m_items[m_current];
	QFont small = font();
	small.setPointSizeF(font().pointSizeF() - 2);
	const QString note = item.note.isEmpty() ? QString() : QStringLiteral(" · ") + item.note;
	const int textWidth = fontMetrics().horizontalAdvance(item.text);
	const int noteWidth = QFontMetrics(small).horizontalAdvance(note);
	const int available = width() - 40;
	int x = 14 + qMax(0, (available - 14 - textWidth - noteWidth) / 2);
	p.setPen(textColor);
	const QString shown = fontMetrics().elidedText(item.text, Qt::ElideRight, available - 14);
	p.drawText(QRect(x, 0, available, height()), Qt::AlignVCenter | Qt::AlignLeft, shown);
	if (!note.isEmpty() && textWidth + noteWidth < available - 14) {
		p.setFont(small);
		p.setPen(noteColor);
		p.drawText(QRect(x + textWidth, 1, noteWidth + 2, height()), Qt::AlignVCenter | Qt::AlignLeft, note);
	}
}

void DropDown::showMenu()
{
	QMenu menu(this);
	roundMenu(&menu);
	menu.setObjectName(QStringLiteral("panelMenu"));
	for (int i = 0; i < m_items.size(); ++i) {
		const Item & item = m_items[i];
		if (item.separator) {
			menu.addSeparator();
			continue;
		}
		QAction * action = menu.addAction(item.note.isEmpty() ? item.text : item.text + QStringLiteral("  ·  ") + item.note);
		action->setEnabled(item.enabled);
		action->setCheckable(true);
		action->setChecked(i == m_current);
		action->setData(i);
	}
	menu.setMinimumWidth(width());
	QAction * chosen = menu.exec(mapToGlobal(QPoint(0, height() + 4)));
	if (!chosen)
		return;
	const int index = chosen->data().toInt();
	if (index == m_current)
		return;
	m_current = index;
	update();
	emit activated(m_items[index].data);
}

void DropDown::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void DropDown::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

// ------------------------------------------------------------------ LinkButton

LinkButton::LinkButton(const QString & text, QWidget * parent)
	: QAbstractButton(parent)
{
	setText(text);
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
	setObjectName(QStringLiteral("linkButton"));
}

QSize LinkButton::sizeHint() const
{
	return QSize(fontMetrics().horizontalAdvance(text()) + 8, fontMetrics().height() + 8);
}

void LinkButton::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	QFont f = font();
	f.setUnderline(true);
	p.setFont(f);
	p.setPen(m_hovered ? PanelTheme::text() : PanelTheme::grey(0xa8));
	p.drawText(rect(), Qt::AlignCenter, text());
}

void LinkButton::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void LinkButton::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

// -------------------------------------------------------------------- ColorDot

ColorDot::ColorDot(QWidget * parent)
	: QAbstractButton(parent)
{
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
	setFixedSize(sizeHint());
}

void ColorDot::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QPointF c = QRectF(rect()).center();
	if (m_hovered) {
		p.setPen(QPen(knob(), 1.5));
		p.setBrush(Qt::NoBrush);
		p.drawEllipse(c, 14.0, 14.0);
	}
	p.setPen(QPen(PanelTheme::overlay(40), 1));
	p.setBrush(isEnabled() ? m_color : m_color.darker(250));
	p.drawEllipse(c, 11.0, 11.0);
}

void ColorDot::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void ColorDot::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

// -------------------------------------------------------------- ColorSwatchRow

namespace
{
	constexpr double SwatchRadius = 11.0;
	constexpr double SwatchPitch = 32.0;

	QColor disabledSwatch(QColor color)
	{
		if (!isLight())
			return color.darker(250);
		color.setAlpha(70);
		return color;
	}
}

ColorSwatchRow::ColorSwatchRow(const QList<QColor> & presets, QWidget * parent)
	: QWidget(parent), m_presets(presets)
{
	setMouseTracking(true);
	setCursor(Qt::PointingHandCursor);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void ColorSwatchRow::setCurrent(const QColor & color)
{
	m_current = color;
	update();
}

QList<QColor> ColorSwatchRow::swatches() const
{
	QList<QColor> list = m_presets;
	bool isPreset = false;
	for (const QColor & c : m_presets)
		if (c.rgb() == m_current.rgb())
			isPreset = true;
	if (m_current.isValid() && !isPreset)
		list << m_current;
	return list;
}

QSize ColorSwatchRow::sizeHint() const
{
	return QSize(int(SwatchPitch * (m_presets.size() + 2)), 34);
}

QRectF ColorSwatchRow::slotRect(int index) const
{
	const double cx = SwatchRadius + 3 + index * SwatchPitch;
	return QRectF(cx - SwatchRadius - 3, height() / 2.0 - SwatchRadius - 3, 2 * SwatchRadius + 6, 2 * SwatchRadius + 6);
}

int ColorSwatchRow::indexAt(const QPoint & pos) const
{
	const int count = swatches().size() + 1;
	for (int i = 0; i < count; ++i)
		if (slotRect(i).contains(pos))
			return i;
	return -1;
}

void ColorSwatchRow::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QList<QColor> list = swatches();
	for (int i = 0; i < list.size(); ++i) {
		const QPointF c = slotRect(i).center();
		const bool selected = list[i].rgb() == m_current.rgb() && isEnabled();
		if (selected || i == m_hovered) {
			p.setPen(QPen(selected ? knob() : PanelTheme::grey(0x80), 1.6));
			p.setBrush(Qt::NoBrush);
			p.drawEllipse(c, SwatchRadius + 3.2, SwatchRadius + 3.2);
		}
		p.setPen(QPen(PanelTheme::overlay(36), 1));
		p.setBrush(isEnabled() ? list[i] : disabledSwatch(list[i]));
		p.drawEllipse(c, SwatchRadius - 0.5, SwatchRadius - 0.5);
	}
	// "+" opens the full color picker
	const QRectF plus = slotRect(list.size());
	p.setPen(QPen(m_hovered == list.size() ? knob() : PanelTheme::grey(0x60), 1.3, Qt::DashLine));
	p.setBrush(Qt::NoBrush);
	p.drawEllipse(plus.center(), SwatchRadius - 0.5, SwatchRadius - 0.5);
	paintIcon(p, Icon::Plus, QRectF(plus.center().x() - 8, plus.center().y() - 8, 16, 16),
			  isEnabled() ? PanelTheme::icon() : textDisabled());
}

void ColorSwatchRow::mouseMoveEvent(QMouseEvent * event)
{
	const int index = indexAt(event->position().toPoint());
	if (index != m_hovered) {
		m_hovered = index;
		update();
	}
	QWidget::mouseMoveEvent(event);
}

void ColorSwatchRow::mouseReleaseEvent(QMouseEvent * event)
{
	const int index = indexAt(event->position().toPoint());
	const QList<QColor> list = swatches();
	if (index >= 0 && index < list.size())
		emit colorPicked(list[index]);
	else if (index == list.size())
		emit customRequested();
	QWidget::mouseReleaseEvent(event);
}

void ColorSwatchRow::leaveEvent(QEvent * event)
{
	m_hovered = -1;
	update();
	QWidget::leaveEvent(event);
}

// ------------------------------------------------------------------ ScrollBody

ScrollBody::ScrollBody(QWidget * parent)
	: QWidget(parent)
{
	auto * outer = new QVBoxLayout(this);
	outer->setContentsMargins(0, 0, 0, 0);
	auto * scroll = new QScrollArea(this);
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	auto * content = new QWidget(scroll);
	m_layout = new QVBoxLayout(content);
	m_layout->setContentsMargins(ContentSideMargin, 4, ContentSideMargin - 6, 24);
	m_layout->setSpacing(16);
	scroll->setWidget(content);
	outer->addWidget(scroll);
}

// ------------------------------------------------------------------- helpers

QLabel * makeHint(const QString & text, QWidget * parent)
{
	auto * label = new QLabel(text, parent);
	label->setObjectName(QStringLiteral("hint"));
	label->setWordWrap(true);
	return label;
}

QColor pickColor(QWidget * anchor, const QColor & initial, const std::function<void(const QColor &)> & preview)
{
	// Parentless, so the panel's stylesheet does not leak into it; kept above
	// the panel, which stays open while one of our own windows is active.
	QColorDialog dialog(initial);
	dialog.setWindowTitle(QObject::tr("Pick a color"));
	dialog.setWindowFlag(Qt::WindowStaysOnTopHint);
	dialog.setOption(QColorDialog::DontUseNativeDialog);
	dialog.setStyleSheet(PanelTheme::themed(QStringLiteral(
		"QWidget { background: #262626; color: #e4e4e4; font-family: 'Segoe UI'; font-size: 9pt; }"
		"QLineEdit, QSpinBox { background: #1f1f1f; border: 1px solid #3a3a3a; border-radius: 4px; padding: 2px 4px; }"
		"QPushButton { background: #333333; border: 1px solid #444444; border-radius: 6px; padding: 5px 14px; }"
		"QPushButton:hover { background: #3c3c3c; }")));
	if (preview)
		QObject::connect(&dialog, &QColorDialog::currentColorChanged, preview);

	if (anchor) {
		const QRect area = anchor->window()->frameGeometry();
		dialog.adjustSize();
		dialog.move(qMax(0, area.left() - dialog.width() - 8), area.bottom() - dialog.height());
	}
	const bool accepted = dialog.exec() == QDialog::Accepted;
	if (anchor) {
		anchor->window()->raise();
		anchor->window()->activateWindow();
	}
	if (!accepted) {
		if (preview)
			preview(initial);
		return QColor();
	}
	return dialog.selectedColor();
}

// ------------------------------------------------------------- BrightnessPopup

BrightnessPopup::BrightnessPopup(QWidget * parent)
	: QFrame(parent)
{
	// A child of the panel, not a window: it opens on hover and must not
	// take the focus or grab the mouse.
	hide();
	setObjectName(QStringLiteral("brightnessPopup"));
	auto * layout = new QHBoxLayout(this);
	layout->setContentsMargins(12, 6, 14, 6);
	m_slider = new QSlider(Qt::Horizontal, this);
	m_slider->setRange(0, 100);
	m_slider->setFixedWidth(130);
	m_slider->setCursor(Qt::PointingHandCursor);
	m_slider->setFocusPolicy(Qt::NoFocus);
	layout->addWidget(m_slider);
	m_value = new QLabel(this);
	m_value->setObjectName(QStringLiteral("sliderValue"));
	m_value->setFixedWidth(m_value->fontMetrics().horizontalAdvance(QStringLiteral("100%")) + 4);
	m_value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	layout->addWidget(m_value);
	setFixedHeight(36);
	connect(m_slider, &QSlider::valueChanged, this, [this](int value) {
		m_value->setText(QStringLiteral("%1%").arg(value));
		emit valueChanged(value);
	});
}

void BrightnessPopup::setValue(int value)
{
	const QSignalBlocker blocker(m_slider);
	m_slider->setValue(value);
	m_value->setText(QStringLiteral("%1%").arg(value));
}

void BrightnessPopup::showAt(const QPoint & leftCenter)
{
	adjustSize();
	move(leftCenter.x(), leftCenter.y() - height() / 2);
	show();
	raise();
}

bool BrightnessPopup::isSliderDown() const
{
	return m_slider->isSliderDown();
}

void BrightnessPopup::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(QPen(border(), 1));
	p.setBrush(isLight() ? control() : navBar());
	p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
}

}
