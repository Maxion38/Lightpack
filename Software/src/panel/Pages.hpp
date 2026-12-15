/*
 * Pages.hpp
 *
 * The Settings and Plugins tabs, and the "App & device" page behind the gear.
 */

#pragma once

#include <QList>
#include <QPointer>
#include <QRgb>

#include "ModeBodies.hpp"

class Plugin;
class QLineEdit;
class QPushButton;

namespace Panel
{
class PanelController;

// ------------------------------------------------------------------ Settings

class SettingsPage : public ModeBody
{
	Q_OBJECT
public:
	SettingsPage(PanelController * controller, QWidget * parent = nullptr);
public slots:
	void updateFromSettings() override;
private:
	PanelController * m_controller;
	SliderRow * m_brightness;
	SliderRow * m_brightnessCap;
	SliderRow * m_gamma;
	ToggleSwitch * m_dithering;
	ToggleSwitch * m_afterExit;
	ToggleSwitch * m_afterScreenOff;
	ToggleSwitch * m_afterLock;
	ToggleSwitch * m_afterSuspend;
	ToggleSwitch * m_sendOnlyChanges;
	QWidget * m_lightpackOptions;
	SliderRow * m_smooth;
	SliderRow * m_colorDepth;
	SliderRow * m_refreshDelay;
	ToggleSwitch * m_usbPowerLed;
	ToggleSwitch * m_ping;
};

// ------------------------------------------------------------------- Plugins

class PluginCard : public QWidget
{
	Q_OBJECT
public:
	PluginCard(Plugin * plugin, QWidget * parent = nullptr);
	Plugin * plugin() const { return m_plugin; }
	void setInControl(bool inControl);
	QSize sizeHint() const override { return QSize(300, 80); }
signals:
	void enabledToggled(Plugin * plugin, bool enabled);
	void dragMoved(PluginCard * card, int globalY);
	void dragFinished();
protected:
	void paintEvent(QPaintEvent * event) override;
	void mousePressEvent(QMouseEvent * event) override;
	void mouseMoveEvent(QMouseEvent * event) override;
	void mouseReleaseEvent(QMouseEvent * event) override;
private:
	QRect handleRect() const;
	Plugin * m_plugin;
	ToggleSwitch * m_toggle;
	bool m_dragging = false;
	bool m_inControl = false;
};

class PluginsPage : public ModeBody
{
	Q_OBJECT
public:
	PluginsPage(PanelController * controller, QWidget * parent = nullptr);
public slots:
	void updateFromSettings() override;
	void setPlugins(const QList<Plugin *> & plugins);
	void updateStatus();
private:
	void moveCard(PluginCard * card, int globalY);
	QVBoxLayout * m_list;
	QLabel * m_empty;
	QList<PluginCard *> m_cards;
	PanelController * m_controller;
};

// ------------------------------------------------------------- App & device

// The colors sent to the "Virtual" test device
class VirtualLedsView : public QWidget
{
	Q_OBJECT
public:
	explicit VirtualLedsView(QWidget * parent = nullptr);
	void setColors(const QList<QRgb> & colors);
protected:
	void paintEvent(QPaintEvent * event) override;
	void resizeEvent(QResizeEvent * event) override;
private:
	void updateHeight();
	QList<QRgb> m_colors;
};

class AppPage : public ModeBody
{
	Q_OBJECT
public:
	AppPage(PanelController * controller, QWidget * parent = nullptr);
public slots:
	void updateFromSettings() override;
	void updateStatus();
	void setVirtualLedColors(const QList<QRgb> & colors);
private:
	bool confirm(const QString & question, const QString & action);
	PanelController * m_controller;
	QLabel * m_deviceName;
	QLabel * m_deviceStatus;
	QLabel * m_fps;
	QLabel * m_fpsWarning;
	QLabel * m_controlledBy;
	VirtualLedsView * m_virtualLeds;
	QLineEdit * m_profileName;
	QPushButton * m_deleteProfile;
	ToggleSwitch * m_api;
	ToggleSwitch * m_apiLocalOnly;
	QLineEdit * m_apiPort;
	QLabel * m_apiError;
	QLineEdit * m_apiKey;
	DropDown * m_language;
	DropDown * m_theme;
	ToggleSwitch * m_checkUpdates;
	ToggleSwitch * m_installUpdates;
	DropDown * m_logging;
};

}
