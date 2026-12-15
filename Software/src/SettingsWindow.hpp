/*
 * SettingsWindow.hpp
 *
 *	Created on: 26.07.2010
 *		Author: Mike Shatohin (brunql)
 *		Project: Lightpack
 *
 *	Lightpack is very simple implementation of the backlight for a laptop
 *
 *	Copyright (c) 2010, 2011 Mike Shatohin, mikeshatohin [at] gmail.com
 *
 *	Lightpack is free software: you can redistribute it and/or modify
 *	it under the terms of the GNU General Public License as published by
 *	the Free Software Foundation, either version 2 of the License, or
 *	(at your option) any later version.
 *
 *	Lightpack is distributed in the hope that it will be useful,
 *	but WITHOUT ANY WARRANTY; without even the implied warranty of
 *	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	See the
 *	GNU General Public License for more details.
 *
 *	You should have received a copy of the GNU General Public License
 *	along with this program.	If not, see <http://www.gnu.org/licenses/>.
 *
 */


#pragma once

#include <QList>
#include <QRgb>
#include <QWidget>

#include "Settings.hpp"
#ifdef SOUNDVIZ_SUPPORT
#include "SoundManagerBase.hpp"
#endif
#include "enums.hpp"
#include "Plugin.hpp"
#include "panel/PanelController.hpp"

class QTranslator;
class SysTrayIcon;
namespace Panel { class MainPanel; }

/*!
	Owns the tray icon and the panel, and connects them to the rest of the app:
	lights on/off, profiles, plugins, language, theme, updates.

	It is never shown. It is a widget because screen capture, sound and the
	Windows session events (lock, sleep...) need a window handle.
*/
class SettingsWindow : public QWidget, public Panel::PanelController {
	Q_OBJECT
public:
	explicit SettingsWindow(QWidget *parent = nullptr);
	~SettingsWindow();

	void startBacklight();
	void createTrayIcon(); // and the panel
	void connectSignalsSlots();

signals:
	void showLedWidgets(bool visible);
	void setColoredLedWidget(bool colored);
	void requestFirmwareVersion();
#ifdef SOUNDVIZ_SUPPORT
	void requestSoundVizDevices();
	void requestSoundVizVisualizers();
#endif
	void backlightStatusChanged(Backlight::Status);
	void reloadPlugins();

public slots:
	void ledDeviceOpenSuccess(bool isSuccess);
	void ledDeviceCallSuccess(bool isSuccess);
	void ledDeviceFirmwareVersionResult(const QString & fwVersion);
	void refreshAmbilightEvaluated(double updateResultMs);

	void setDeviceLockViaAPI(const DeviceLocked::DeviceLockStatus status, const QList<QString>& modules);
	void setBacklightStatus(Backlight::Status);
	void backlightOn();
	void backlightOff();
	void profileSwitch(const QString & configName);
	void updateVirtualLedsColors(const QList<QRgb> & colors);
	void onApiServer_ErrorOnStartListening(const QString& errorMessage);
	void onApiServer_StartErrorCleared();
	void processMessage(const QString &message);

#ifdef SOUNDVIZ_SUPPORT
	void updateAvailableSoundVizDevices(const QList<SoundManagerDeviceInfo> & devices, int recommended);
	void updateAvailableSoundVizVisualizers(const QList<SoundManagerVisualizerInfo> & visualizers, int recommended);
#endif

	void updatePlugin(const QList<Plugin*>& plugins);

	void quit();
	void onPostInit();

protected:
	void changeEvent(QEvent *e) override;

private slots:
	void handleProfileLoaded(const QString & configName);
	void onLightpackModeChanged(Lightpack::Mode);
	void updateTrayStatus();
	void applyTheme(); // panel and tray menu

public:
	// Panel::PanelController
	void switchProfile(const QString & name) override;
	QString createProfile() override;
	bool renameCurrentProfile(const QString & name) override;
	void deleteCurrentProfile() override;
	void resetCurrentProfile() override;
	void openCurrentProfileFile() override;
	QList<Plugin *> plugins() const override;
	void setPluginEnabled(Plugin * plugin, bool enabled) override;
	void setPluginOrder(const QList<Plugin *> & order) override;
	void reloadAllPlugins() override;
	void openPluginsFolder() override;
	QStringList languages() const override;
	int currentLanguage() const override;
	void setLanguage(int index) override;
	void setLoggingLevel(int level) override;
	void openLogsFolder() override;
	bool isDeviceResponding() const override;
	QString deviceFirmware() const override;
	void runSetupWizard() override;
	bool isBacklightOn() const override;
	void setBacklightOn(bool on) override;
	double ledFps() const override { return m_ledFps; }
	bool isLedFpsTooHigh() const override { return m_isLedFpsTooHigh; }
	DeviceLocked::DeviceLockStatus lockStatus() const override { return m_deviceLockStatus; }
	QString lockingPlugin() const override { return m_deviceLockModule; }
	bool isPluginInControl(const Plugin * plugin) const override;
	QString apiError() const override { return m_apiError; }
private:
	void updateTrayProfiles();
	void loadTranslation(const QString & language);
	void openFile(const QString & filePath);
	void openFolder(const QString & path);

	SysTrayIcon *m_trayIcon = nullptr;
	Panel::MainPanel *m_panel = nullptr;
	QTranslator *m_translator = nullptr;

	// Main backlight status for all modes (Grab, MoodLamp, etc.)
	Backlight::Status m_backlightStatus{ Backlight::StatusOn };
	DeviceLocked::DeviceLockStatus m_deviceLockStatus{ DeviceLocked::Unlocked };
	QList<QString> m_deviceLockKey;
	QString m_deviceLockModule;

	double m_ledFps{ 0 };
	bool m_isLedFpsTooHigh{ false };
	Lightpack::Mode m_ledFpsMode{ Lightpack::UnknownMode };
	QString m_apiError;
	QString m_deviceFirmware;

	QList<Plugin*> _plugins; // sorted by priority
};
