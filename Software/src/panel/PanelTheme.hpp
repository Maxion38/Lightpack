/*
 * PanelTheme.hpp
 *
 * Colors, sizes and icons shared by the compact panel UI.
 * Icons are drawn with QPainter so they need no image files and no QtSvg.
 */

#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

class QPainter;
class QRectF;

class QMenu;

namespace PanelTheme
{
	// Window
	constexpr int PanelWidth = 440;
	constexpr int PanelHeight = 680;
	constexpr int ShadowMargin = 14;   // transparent border holding the drop shadow
	constexpr int CornerRadius = 14;
	constexpr int TitleBarHeight = 48;
	constexpr int NavBarHeight = 72;
	constexpr int ContentSideMargin = 40;

	// Colors. They are written as the dark theme's; themed() gives the light
	// theme's equivalent of each one (see the table in PanelTheme.cpp).
	bool isLight();
	void setLight(bool isLight);
	QColor themed(const QColor & darkColor);
	QString themed(const QString & css);   // every #rrggbb in a stylesheet or HTML
	QColor overlay(int alpha);             // hover veil: white on dark, black on light
	inline QColor grey(int v)     { return themed(QColor(v, v, v)); }

	inline QColor titleBar()      { return grey(0x29); }
	inline QColor body()          { return grey(0x1f); }
	inline QColor navBar()        { return grey(0x1a); }
	inline QColor border()        { return grey(0x38); }
	inline QColor text()          { return grey(0xe4); }
	inline QColor textSecondary() { return grey(0x8c); }
	inline QColor textDisabled()  { return grey(0x5c); }
	inline QColor icon()          { return grey(0xb8); }
	inline QColor iconActive()    { return grey(0xec); }
	inline QColor line()          { return grey(0x3a); }
	inline QColor cardBorder()    { return isLight() ? line() : grey(0x33); }
	inline QColor control()       { return grey(0x26); }
	inline QColor controlHover()  { return grey(0x30); }
	inline QColor knob()          { return grey(0xd4); }
	inline QColor sun()           { return QColor(0xf8, 0x89, 0x12); }
	inline QColor moon()          { return themed(QColor(0xa9, 0xb8, 0xd6)); }
	inline QColor running()       { return themed(QColor(0x4a, 0xde, 0x80)); }

	// The application-wide stylesheet for panel widgets (from :/panel/panel.qss)
	QString styleSheet();

	enum class Icon {
		Sun,
		Moon,
		Sparkle,
		ChevronDown,
		Gear,
		Close,
		Monitor,
		Puzzle,
		Sliders,
		Lamp,
		SoundWave,
		Plus,
		Layers,
		Undo,
		Save,
	};

	// Draws icon into rect (stroke width scales with the rect)
	void paintIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color);

	// Filled version, for the current tab. Icons that cannot be filled get thicker lines.
	void paintFilledIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color);

	// Icon rendered at 1x and 2x, normal + active (checked/hovered) colors
	QIcon makeIcon(Icon icon, int size, const QColor & normal, const QColor & active);

	// Lets a menu show the rounded corners of the stylesheet
	void roundMenu(QMenu * menu);

	// Full look for a menu that is not a child of the panel (tray menu)
	void styleMenu(QMenu * menu);
}
