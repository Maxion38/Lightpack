/*
 * PanelController.hpp
 *
 * Actions the panel cannot do through Settings alone (profiles, plugins,
 * language, wizard...). SettingsWindow implements it, so the panel and the
 * classic window always agree.
 */

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "enums.hpp"

class Plugin;

namespace Panel
{

class PanelController
{
public:
	virtual ~PanelController() = default;

	// Profiles (the current one is Settings::getCurrentProfileName())
	virtual void switchProfile(const QString & name) = 0;
	virtual QString createProfile() = 0;                    // returns the new profile's name
	virtual bool renameCurrentProfile(const QString & name) = 0;
	virtual void deleteCurrentProfile() = 0;
	virtual void resetCurrentProfile() = 0;
	virtual void openCurrentProfileFile() = 0;

	// Plugins, sorted by priority (first = highest)
	virtual QList<Plugin *> plugins() const = 0;
	virtual void setPluginEnabled(Plugin * plugin, bool enabled) = 0;
	virtual void setPluginOrder(const QList<Plugin *> & order) = 0;
	virtual void reloadAllPlugins() = 0;
	virtual void openPluginsFolder() = 0;

	// App
	virtual QStringList languages() const = 0;
	virtual int currentLanguage() const = 0;
	virtual void setLanguage(int index) = 0;
	virtual void setLoggingLevel(int level) = 0;
	virtual void openLogsFolder() = 0;
	virtual bool isDeviceResponding() const = 0;
	virtual QString deviceFirmware() const = 0;             // empty unless it is a Lightpack
	virtual void runSetupWizard() = 0;
	virtual void showClassicSettings() = 0;

	// Lights on/off (the tray's "Turn on/off")
	virtual bool isBacklightOn() const = 0;
	virtual void setBacklightOn(bool on) = 0;

	// Live status. MainPanel::updateStatus() is called when any of it changes.
	virtual double ledFps() const = 0;                      // 0 = nothing is being sent
	virtual bool isLedFpsTooHigh() const = 0;               // more than the serial port can carry
	virtual DeviceLocked::DeviceLockStatus lockStatus() const = 0;
	virtual QString lockingPlugin() const = 0;              // name of the plugin holding the lock, if any
	virtual bool isPluginInControl(const Plugin * plugin) const = 0;
	virtual QString apiError() const = 0;                   // why the API server could not start
};

}
