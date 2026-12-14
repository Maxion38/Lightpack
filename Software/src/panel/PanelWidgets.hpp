/*
 * PanelWidgets.hpp
 *
 * Small custom-painted widgets for the compact panel UI.
 */

#pragma once

#include <functional>

#include <QAbstractButton>
#include <QFrame>
#include <QWidget>

#include "PanelTheme.hpp"

class QLabel;
class QSlider;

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
	void setIconColor(const QColor & color) { m_color = color; update(); }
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
	QColor m_color;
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

// Popup with a single slider, shown next to the sun icon
class BrightnessPopup : public QFrame
{
	Q_OBJECT
public:
	explicit BrightnessPopup(QWidget * parent = nullptr);
	void setValue(int value);
	void popupAt(const QPoint & globalLeftCenter);
signals:
	void valueChanged(int value);
protected:
	void paintEvent(QPaintEvent * event) override;
private:
	QSlider * m_slider;
};

}
