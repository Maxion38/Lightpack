/*
 * PanelWidgets.hpp
 *
 * Small custom-painted widgets for the compact panel UI.
 */

#pragma once

#include <functional>

#include <QAbstractButton>
#include <QFrame>
#include <QVariant>
#include <QWidget>

#include "PanelTheme.hpp"

class QLabel;
class QSlider;
class QVBoxLayout;

namespace Panel
{

// On/off switch with its label on the right ("Average color on all LEDs")
class ToggleSwitch : public QAbstractButton
{
	Q_OBJECT
public:
	explicit ToggleSwitch(const QString & text = QString(), QWidget * parent = nullptr);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	bool hitButton(const QPoint & pos) const override;
};

// Centered title between two thin lines: ——— General ———
class SectionHeader : public QWidget
{
	Q_OBJECT
public:
	explicit SectionHeader(const QString & text, QWidget * parent = nullptr);
	void setText(const QString & text);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
private:
	QString m_text;
};

// Flat icon-only button (title bar: gear, close)
class IconButton : public QAbstractButton
{
	Q_OBJECT
public:
	IconButton(PanelTheme::Icon icon, int iconSize, QWidget * parent = nullptr);
	void setIconColor(QColor (*color)()) { m_color = color; update(); } // a PanelTheme color
	void setIconKind(PanelTheme::Icon icon) { m_icon = icon; update(); }
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
	void wheelEvent(QWheelEvent * event) override;
signals:
	void wheelSteps(int steps);
private:
	PanelTheme::Icon m_icon;
	int m_iconSize;
	QColor (*m_color)();
	bool m_hovered = false;
};

// Bottom navigation tab: icon with an underline when selected
class NavTabButton : public QAbstractButton
{
	Q_OBJECT
public:
	NavTabButton(PanelTheme::Icon icon, const QString & toolTip, QWidget * parent = nullptr);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	PanelTheme::Icon m_icon;
	bool m_hovered = false;
};

// Round button in the style of the mode selector, with an icon
class RoundButton : public QAbstractButton
{
	Q_OBJECT
public:
	explicit RoundButton(PanelTheme::Icon icon, QWidget * parent = nullptr);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	PanelTheme::Icon m_icon;
	bool m_hovered = false;
};

// Rounded pill showing an icon, a label and a chevron (mode selector)
class PillButton : public QAbstractButton
{
	Q_OBJECT
public:
	explicit PillButton(QWidget * parent = nullptr);
	void setIconKind(PanelTheme::Icon icon) { m_icon = icon; update(); }
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	PanelTheme::Icon m_icon = PanelTheme::Icon::Monitor;
	bool m_hovered = false;
};

// Small text with a chevron, opens a menu (profile switcher)
class TextDropButton : public QAbstractButton
{
	Q_OBJECT
public:
	explicit TextDropButton(QWidget * parent = nullptr);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	bool m_hovered = false;
};

// Label on top, slider + grey value on the line below
class SliderRow : public QWidget
{
	Q_OBJECT
public:
	SliderRow(const QString & title, int min, int max, QWidget * parent = nullptr);
	QSlider * slider() const { return m_slider; }
	void setValue(int value);                 // without emitting valueChanged
	void setValueFormatter(std::function<QString(int)> formatter);
	void setTitle(const QString & title);
signals:
	void valueChanged(int value);
private:
	void updateValueLabel(int value);
	QLabel * m_title;
	QSlider * m_slider;
	QLabel * m_value;
	std::function<QString(int)> m_formatter;
};

// Radio button with an optional grey note: "Keep subtle lights · recommended"
class RadioChoice : public QAbstractButton
{
	Q_OBJECT
public:
	RadioChoice(const QString & text, const QString & note = QString(), QWidget * parent = nullptr);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	bool hitButton(const QPoint & pos) const override;
private:
	QString m_note;
};

// Compact dropdown showing "Eco · 10 FPS"; opens a menu of items
class DropDown : public QAbstractButton
{
	Q_OBJECT
public:
	struct Item {
		QString text;
		QString note;
		QVariant data;
		bool enabled = true;
		bool separator = false;
	};

	explicit DropDown(QWidget * parent = nullptr);
	void setItems(const QList<Item> & items);
	void setCurrentData(const QVariant & data);
	QVariant currentData() const;
	QSize sizeHint() const override;
signals:
	void activated(const QVariant & data);
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	void showMenu();
	QList<Item> m_items;
	int m_current = -1;
	bool m_hovered = false;
};

// Underlined grey text button: "More options"
class LinkButton : public QAbstractButton
{
	Q_OBJECT
public:
	explicit LinkButton(const QString & text, QWidget * parent = nullptr);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	bool m_hovered = false;
};

// One clickable color circle
class ColorDot : public QAbstractButton
{
	Q_OBJECT
public:
	explicit ColorDot(QWidget * parent = nullptr);
	void setColor(const QColor & color) { m_color = color; update(); }
	QColor color() const { return m_color; }
	QSize sizeHint() const override { return QSize(30, 30); }
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	QColor m_color;
	bool m_hovered = false;
};

// A row of preset color circles plus "+": one click picks a color
class ColorSwatchRow : public QWidget
{
	Q_OBJECT
public:
	ColorSwatchRow(const QList<QColor> & presets, QWidget * parent = nullptr);
	void setCurrent(const QColor & color);
	QSize sizeHint() const override;
signals:
	void colorPicked(const QColor & color);
	void customRequested();
protected:
	void paintEvent(QPaintEvent * event) override;
	void mouseMoveEvent(QMouseEvent * event) override;
	void mouseReleaseEvent(QMouseEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	QList<QColor> swatches() const; // presets, plus the current color if it is not one of them
	int indexAt(const QPoint & pos) const; // swatch index, swatches().size() for "+", -1 for none
	QRectF slotRect(int index) const;
	QList<QColor> m_presets;
	QColor m_current;
	int m_hovered = -1;
};

// Scrollable page body with the standard side margins
class ScrollBody : public QWidget
{
	Q_OBJECT
public:
	explicit ScrollBody(QWidget * parent = nullptr);
	QVBoxLayout * contentLayout() const { return m_layout; }
private:
	QVBoxLayout * m_layout;
};

// Opens a color picker above the panel; preview is called live while the
// user browses colors. Returns the chosen color, or an invalid one if cancelled.
QColor pickColor(QWidget * anchor, const QColor & initial, const std::function<void(const QColor &)> & preview);

// Grey explanation line under a setting
QLabel * makeHint(const QString & text, QWidget * parent);

// Popup with a single slider, shown next to the sun icon
class BrightnessPopup : public QFrame
{
	Q_OBJECT
public:
	explicit BrightnessPopup(QWidget * parent);
	void setValue(int value);
	void showAt(const QPoint & leftCenter);   // in the parent's coordinates
	bool isSliderDown() const;
signals:
	void valueChanged(int value);
protected:
	void paintEvent(QPaintEvent * event) override;
private:
	QSlider * m_slider;
	QLabel * m_value;
};

}
