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

	// Colors
	inline QColor titleBar()      { return QColor(0x29, 0x29, 0x29); }
	inline QColor body()          { return QColor(0x1f, 0x1f, 0x1f); }
	inline QColor navBar()        { return QColor(0x1a, 0x1a, 0x1a); }
	inline QColor border()        { return QColor(0x38, 0x38, 0x38); }
	inline QColor text()          { return QColor(0xe4, 0xe4, 0xe4); }
	inline QColor textSecondary() { return QColor(0x8c, 0x8c, 0x8c); }
	inline QColor textDisabled()  { return QColor(0x5c, 0x5c, 0x5c); }
	inline QColor icon()          { return QColor(0xb8, 0xb8, 0xb8); }
	inline QColor iconActive()    { return QColor(0xec, 0xec, 0xec); }
	inline QColor line()          { return QColor(0x3a, 0x3a, 0x3a); }
	inline QColor control()       { return QColor(0x26, 0x26, 0x26); }
	inline QColor controlHover()  { return QColor(0x30, 0x30, 0x30); }
	inline QColor knob()          { return QColor(0xd4, 0xd4, 0xd4); }
	inline QColor sun()           { return QColor(0xf8, 0x89, 0x12); }
	inline QColor running()       { return QColor(0x4a, 0xde, 0x80); }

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
	};

	// Draws icon into rect (stroke width scales with the rect)
	void paintIcon(QPainter & painter, Icon icon, const QRectF & rect, const QColor & color);

	// Icon rendered at 1x and 2x, normal + active (checked/hovered) colors
	QIcon makeIcon(Icon icon, int size, const QColor & normal, const QColor & active);

	// Lets a menu show the rounded corners of the stylesheet
	void roundMenu(QMenu * menu);

	// Full look for a menu that is not a child of the panel (tray menu)
	void styleMenu(QMenu * menu);
}
