/*
 * SettingsWindow.cpp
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

#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QGuiApplication>
#include <QMessageBox>
#include <QProcess>
#include <QRegularExpression>
#include <QStyleHints>
#include <QTimer>
#include <QTranslator>
#include <QUrl>

#include "LightpackApplication.hpp"
#include "SettingsWindow.hpp"
#include "Settings.hpp"
#include "enums.hpp"
#include "debug.h"
#include "LogWriter.hpp"
#include "Plugin.hpp"
#include "systrayicon/SysTrayIcon.hpp"
#include "panel/MainPanel.hpp"
#include "panel/PanelTheme.hpp"
#include "version.h"
#ifdef Q_OS_WIN
#include "WinUtils.hpp"
#endif
#include "PrismatikMath.hpp"

using namespace SettingsScope;

namespace
{
	const QString LightpackDownloadsPageUrl = QStringLiteral("http://code.google.com/p/lightpack/downloads/list");

	// In the order of the language menu, after "System default"
	struct Language { const char * name; const char * locale; };
	const Language Languages[] = {
		{ "English",	"en_EN" },
		{ "Russian",	"ru_RU" },
		{ "Ukrainian",	"uk_UA" },
	};
}

SettingsWindow::SettingsWindow(QWidget *parent) :
	QWidget(parent)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << "thread id: " << this->thread()->currentThreadId();

	setWindowTitle(QStringLiteral("Prismatik"));

	loadTranslation(Settings::getLanguage());

	m_backlightStatus = Settings::isBacklightEnabled() ? Backlight::StatusOn : Backlight::StatusOff;

	DEBUG_LOW_LEVEL << Q_FUNC_INFO << "initialized";
}

SettingsWindow::~SettingsWindow()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;
	delete m_panel;
	delete m_trayIcon;
}

void SettingsWindow::connectSignalsSlots()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	connect(Settings::settingsSingleton(), &Settings::currentProfileInited, this, &SettingsWindow::handleProfileLoaded);
	connect(Settings::settingsSingleton(), &Settings::lightpackModeChanged, this, &SettingsWindow::onLightpackModeChanged);
}

// ----------------------------------------------------------------------------
// Events
// ----------------------------------------------------------------------------

void SettingsWindow::changeEvent(QEvent *e)
{
	QWidget::changeEvent(e);
	if (e->type() != QEvent::LanguageChange)
		return;

	if (m_trayIcon)
		m_trayIcon->retranslateUi();
#ifdef SOUNDVIZ_SUPPORT
	emit requestSoundVizDevices(); // some names are translated
#endif
}

void SettingsWindow::onPostInit()
{
	handleProfileLoaded(Settings::getCurrentProfileName());
	emit requestFirmwareVersion();
#ifdef SOUNDVIZ_SUPPORT
	emit requestSoundVizDevices();
	emit requestSoundVizVisualizers();
#endif

	bool updateJustFailed = false;
	if (!Settings::getAutoUpdatingVersion().isEmpty()) {
		if (Settings::getAutoUpdatingVersion() != QStringLiteral(VERSION_STR)) {
			m_trayIcon->showMessage(tr("Prismatik was updated"), tr("Successfully updated to version %1.").arg(QStringLiteral(VERSION_STR)));
		} else {
			QMessageBox::critical(
				nullptr,
				tr("Prismatik automatic update failed"),
				tr("There was a problem when trying to automatically update Prismatik to the latest version.\n")
				+ tr("You are still on version %1.\n").arg(QStringLiteral(VERSION_STR))
				+ tr("Installing updates automatically was disabled."));
			updateJustFailed = true;
			Settings::setInstallUpdatesEnabled(false);
			m_panel->updateFromSettings();
		}
		Settings::setAutoUpdatingVersion(QLatin1String(""));
	}

	if (Settings::isCheckForUpdatesEnabled() && !updateJustFailed) {
		using namespace std::chrono_literals;
		QTimer::singleShot(10s, m_trayIcon, &SysTrayIcon::checkUpdate);
	}

	// Without a tray icon there is nothing to click on
	if (!QSystemTrayIcon::isSystemTrayAvailable())
		m_panel->showNear(QRect());
}

// ----------------------------------------------------------------------------
// Lights on/off and who controls the LEDs
// ----------------------------------------------------------------------------

void SettingsWindow::setDeviceLockViaAPI(const DeviceLocked::DeviceLockStatus status, const QList<QString>& modules)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << status;
	m_deviceLockStatus = status;
	m_deviceLockKey = modules;

	startBacklight();
}

void SettingsWindow::setBacklightStatus(Backlight::Status status)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	if (m_backlightStatus != Backlight::StatusDeviceError
			|| status == Backlight::StatusOff)
	{
		m_backlightStatus = status;
		emit backlightStatusChanged(m_backlightStatus);
	}

	startBacklight();
}

void SettingsWindow::backlightOn()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	m_backlightStatus = Backlight::StatusOn;
	emit backlightStatusChanged(m_backlightStatus);
	startBacklight();
}

void SettingsWindow::backlightOff()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	m_backlightStatus = Backlight::StatusOff;
	emit backlightStatusChanged(m_backlightStatus);
	startBacklight();
}

void SettingsWindow::startBacklight()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << "m_backlightStatus =" << m_backlightStatus
					<< "m_deviceLockStatus =" << m_deviceLockStatus;

	if (m_deviceLockKey.isEmpty()) {
		m_deviceLockModule.clear();
	} else if (m_deviceLockStatus != DeviceLocked::Api) {
		for (const Plugin * plugin : std::as_const(_plugins)) {
			if (plugin->Guid() == m_deviceLockKey.first())
				m_deviceLockModule = plugin->Name();
		}
	}

	updateTrayStatus();
	if (m_panel)
		m_panel->updateStatus();
}

void SettingsWindow::updateTrayStatus()
{
	DEBUG_MID_LEVEL << Q_FUNC_INFO;

	if (!m_trayIcon)
		return;

	switch (m_backlightStatus)
	{
	case Backlight::StatusOn:
		if (m_deviceLockStatus == DeviceLocked::Api)
			m_trayIcon->setStatus(SysTrayIcon::StatusLockedByApi);
		else if (m_deviceLockStatus == DeviceLocked::Plugin)
			m_trayIcon->setStatus(SysTrayIcon::StatusLockedByPlugin, &m_deviceLockModule);
		else if (m_deviceLockStatus == DeviceLocked::ApiPersist)
			m_trayIcon->setStatus(SysTrayIcon::StatusApiPersist);
		else
			m_trayIcon->setStatus(SysTrayIcon::StatusOn);
		break;
	case Backlight::StatusOff:
		m_trayIcon->setStatus(SysTrayIcon::StatusOff);
		break;
	case Backlight::StatusDeviceError:
		m_trayIcon->setStatus(SysTrayIcon::StatusError);
		break;
	default:
		qWarning() << Q_FUNC_INFO << "m_backlightStatus = " << m_backlightStatus;
		break;
	}
}

void SettingsWindow::onLightpackModeChanged(Lightpack::Mode mode)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << mode;

	if (mode != m_ledFpsMode) {
		// The last measure belongs to the previous mode
		m_ledFpsMode = mode;
		m_ledFps = 0;
		m_isLedFpsTooHigh = false;
	}

	emit showLedWidgets(false); // the panel shows them on request
	emit backlightStatusChanged(m_backlightStatus); // starts the mode
}

// ----------------------------------------------------------------------------
// Messages from the API server, the device and other instances
// ----------------------------------------------------------------------------

void SettingsWindow::onApiServer_ErrorOnStartListening(const QString& errorMessage)
{
	m_apiError = errorMessage;
	if (m_panel)
		m_panel->updateStatus();
}

void SettingsWindow::onApiServer_StartErrorCleared()
{
	if (m_apiError.isEmpty())
		return;
	m_apiError.clear();
	if (m_panel)
		m_panel->updateStatus();
}

void SettingsWindow::processMessage(const QString &message)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << message;

	if (message == QStringLiteral("on"))
		setBacklightStatus(Backlight::StatusOn);
	else if (message == QStringLiteral("off"))
		setBacklightStatus(Backlight::StatusOff);
	else if (message.startsWith(QStringLiteral("set-profile "))) {
		QString profile = message.mid(12);
		profileSwitch(profile);
	} else if (message == QStringLiteral("quitForWizard")) {
		qWarning() << "Wizard was started, quitting!";
		quit();
	} else if (m_panel) { // "alreadyRunning"
		qWarning() << message;
		// Launching Prismatik again opens its panel
		m_panel->showNear(m_trayIcon->iconGeometry());
	}
}

#ifdef SOUNDVIZ_SUPPORT
void SettingsWindow::updateAvailableSoundVizDevices(const QList<SoundManagerDeviceInfo> & devices, int recommended)
{
	if (m_panel)
		m_panel->setSoundVizDevices(devices, recommended);
}

void SettingsWindow::updateAvailableSoundVizVisualizers(const QList<SoundManagerVisualizerInfo> & visualizers, int recommended)
{
	if (m_panel)
		m_panel->setSoundVizVisualizers(visualizers, recommended);
}
#endif

void SettingsWindow::updateVirtualLedsColors(const QList<QRgb> & colors)
{
	if (m_panel)
		m_panel->setVirtualLedColors(colors);
}

void SettingsWindow::ledDeviceOpenSuccess(bool isSuccess)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << isSuccess;

	// Wait for ledDeviceCallSuccess(true) from the post-open replay before
	// clearing StatusDeviceError, so the tray icon does not flap when open()
	// succeeds while writes keep failing.
	if (!isSuccess)
		ledDeviceCallSuccess(false);
}

void SettingsWindow::ledDeviceCallSuccess(bool isSuccess)
{
	DEBUG_HIGH_LEVEL << Q_FUNC_INFO << isSuccess << m_backlightStatus << sender();

	// If Backlight::StatusOff then nothings changed

	if (isSuccess == false)
	{
		if (m_backlightStatus == Backlight::StatusOn) {
			m_backlightStatus = Backlight::StatusDeviceError;
			updateTrayStatus();
		}
		DEBUG_LOW_LEVEL << Q_FUNC_INFO << "Backlight::StatusDeviceError";
	} else {
		if (m_backlightStatus == Backlight::StatusDeviceError) {
			m_backlightStatus = Backlight::StatusOn;
			updateTrayStatus();
		}
	}
}

void SettingsWindow::ledDeviceFirmwareVersionResult(const QString & fwVersion)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << fwVersion;

	m_deviceFirmware = fwVersion;

	if (Settings::getConnectedDevice() == SupportedDevices::DeviceTypeLightpack)
	{
		if (fwVersion == QStringLiteral("5.0") || fwVersion == QStringLiteral("4.3"))
		{
			m_deviceFirmware += QStringLiteral(" (<a href=\"%1\">%2</a>").arg(LightpackDownloadsPageUrl, tr("update firmware"));

			if (Settings::isUpdateFirmwareMessageShown() == false)
			{
				if (m_trayIcon)
					m_trayIcon->showMessage(SysTrayIcon::MessageUpdateFirmware);
				Settings::setUpdateFirmwareMessageShown(true);
			}
		}
	}
}

void SettingsWindow::refreshAmbilightEvaluated(double updateResultMs)
{
	DEBUG_HIGH_LEVEL << Q_FUNC_INFO << updateResultMs;

	const double hz = updateResultMs != 0 ? 1000.0 / updateResultMs : 0; /* ms to hz */
	m_ledFps = hz;
	m_isLedFpsTooHigh = false;

	const SupportedDevices::DeviceType device = Settings::getConnectedDevice();
	if (device == SupportedDevices::DeviceTypeArdulight || device == SupportedDevices::DeviceTypeAdalight) {
		const double ledCount = static_cast<double>(Settings::getNumberOfLeds(device));
		const double baudRate = static_cast<double>(device == SupportedDevices::DeviceTypeAdalight ? Settings::getAdalightSerialPortBaudRate() : Settings::getArdulightSerialPortBaudRate());
		const double theoreticalMaxHz = PrismatikMath::theoreticalMaxFrameRate(ledCount, baudRate);

		DEBUG_HIGH_LEVEL << Q_FUNC_INFO << "Therotical Max Hz for led count and baud rate:" << theoreticalMaxHz << ledCount << baudRate;
		m_isLedFpsTooHigh = theoreticalMaxHz <= hz;
		if (m_isLedFpsTooHigh)
			qWarning() << Q_FUNC_INFO << hz << "FPS went over theoretical max of" << theoreticalMaxHz;
	}

	if (m_panel)
		m_panel->updateStatus();
}

// ----------------------------------------------------------------------------
// Profiles
// ----------------------------------------------------------------------------

void SettingsWindow::profileSwitch(const QString & configName)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << configName;

	if (!Settings::findAllProfiles().contains(configName))
	{
		qCritical() << Q_FUNC_INFO << "No such profile:" << configName;
		return;
	}
	Settings::loadOrCreateProfile(configName);
	updateTrayProfiles();
}

void SettingsWindow::handleProfileLoaded(const QString & configName)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << configName;

	// The device and the modes read the new profile by themselves
	// (LightpackApplication connects them to Settings::currentProfileInited)
	onLightpackModeChanged(Settings::getLightpackMode());
	updateTrayProfiles();
}

void SettingsWindow::updateTrayProfiles()
{
	if (m_trayIcon)
		m_trayIcon->updateProfiles();
}

void SettingsWindow::switchProfile(const QString & name)
{
	profileSwitch(name);
}

QString SettingsWindow::createProfile()
{
	const QStringList profiles = Settings::findAllProfiles();
	const QString baseName = tr("New profile");
	QString name = baseName;
	for (int i = 1; profiles.contains(name); ++i)
		name = QStringLiteral("%1 %2").arg(baseName).arg(i);

	Settings::loadOrCreateProfile(name); // a copy of the current one
	updateTrayProfiles();
	return Settings::getCurrentProfileName();
}

bool SettingsWindow::renameCurrentProfile(const QString & name)
{
	static const QRegularExpression forbidden(QStringLiteral("[<>:\"/\\\\|?*]"));
	const QString trimmed = name.trimmed();
	if (trimmed == Settings::getCurrentProfileName())
		return true;
	if (trimmed.isEmpty() || trimmed.contains(forbidden) || Settings::findAllProfiles().contains(trimmed))
		return false;
	Settings::renameCurrentProfile(trimmed);
	updateTrayProfiles();
	return Settings::getCurrentProfileName() == trimmed;
}

void SettingsWindow::deleteCurrentProfile()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	QStringList profiles = Settings::findAllProfiles();
	if (profiles.size() <= 1) {
		qWarning() << Q_FUNC_INFO << "this is the only profile";
		return;
	}
	const int index = qMax(0, profiles.indexOf(Settings::getCurrentProfileName()));
	profiles.removeAt(index);

	Settings::removeCurrentProfile();
	profileSwitch(profiles.at(qMin(index, int(profiles.size()) - 1)));
}

void SettingsWindow::resetCurrentProfile()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	Settings::resetDefaults();

	// By default backlight is enabled, but make it same as current backlight status for usability purposes
	Settings::setIsBacklightEnabled(m_backlightStatus != Backlight::StatusOff);
}

void SettingsWindow::openCurrentProfileFile()
{
	openFile(Settings::getCurrentProfilePath());
}

void SettingsWindow::openFile(const QString &filePath)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

#ifdef Q_OS_WIN
	const QString nativeFile = QDir::toNativeSeparators(QFileInfo(filePath).absoluteFilePath());
	const DWORD fileAttrs = GetFileAttributesW(reinterpret_cast<LPCWSTR>(nativeFile.utf16()));
	if (fileAttrs == INVALID_FILE_ATTRIBUTES || (fileAttrs & FILE_ATTRIBUTE_DIRECTORY) != 0) {
		qWarning() << Q_FUNC_INFO << "File does not exist or is a directory:" << nativeFile;
		return;
	}
	if (WinUtils::IsUserAdmin()) {
		wchar_t sysDir[MAX_PATH] = {};
		if (GetSystemDirectoryW(sysDir, MAX_PATH) > 0) {
			const QString notepadExe = QString::fromWCharArray(sysDir) + QStringLiteral("\\notepad.exe");
			if (!Plugin::launchProgramUnelevatedDetached(notepadExe, QStringList() << nativeFile, QString())) {
				qWarning() << Q_FUNC_INFO << "Refused to open file with elevated process";
			}
		}
		return;
	}
#endif

	QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
}

void SettingsWindow::openFolder(const QString & path)
{
	const QString nativePath = QDir::toNativeSeparators(QDir(path).absolutePath());
#ifdef Q_OS_WIN
	if (WinUtils::IsUserAdmin()) {
		// Never open an elevated Explorer
		wchar_t winDir[MAX_PATH] = {};
		if (GetWindowsDirectoryW(winDir, MAX_PATH) > 0) {
			const QString explorerExe = QString::fromWCharArray(winDir) + QStringLiteral("\\explorer.exe");
			if (!Plugin::launchProgramUnelevatedDetached(explorerExe, QStringList() << nativePath, QString()))
				qWarning() << Q_FUNC_INFO << "Refused to launch elevated Explorer for" << nativePath;
		}
		return;
	}
#endif
	QDesktopServices::openUrl(QUrl::fromLocalFile(nativePath));
}

// ----------------------------------------------------------------------------
// Plugins
// ----------------------------------------------------------------------------

void SettingsWindow::updatePlugin(const QList<Plugin*>& plugins)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	_plugins = plugins;
	std::sort(_plugins.begin(), _plugins.end(), [](const Plugin * a, const Plugin * b) {
		return a->getPriority() > b->getPriority();
	});
	if (m_panel)
		m_panel->setPlugins(_plugins);
}

QList<Plugin *> SettingsWindow::plugins() const
{
	return _plugins;
}

void SettingsWindow::setPluginEnabled(Plugin * plugin, bool enabled)
{
	if (plugin->isEnabled() != enabled)
		plugin->setEnabled(enabled);
}

void SettingsWindow::setPluginOrder(const QList<Plugin *> & order)
{
	// First = highest priority
	const int count = order.size();
	for (int i = 0; i < count; ++i)
		order[i]->setPriority(count - i);
	_plugins = order;
}

void SettingsWindow::reloadAllPlugins()
{
	for (Plugin * plugin : std::as_const(_plugins))
		plugin->Stop();
	_plugins.clear();
	if (m_panel)
		m_panel->setPlugins(_plugins);
	emit reloadPlugins();
}

void SettingsWindow::openPluginsFolder()
{
	const QString path = Settings::getApplicationDirPath() + QStringLiteral("Plugins");
	QDir().mkpath(path);
	openFolder(path);
}

bool SettingsWindow::isPluginInControl(const Plugin * plugin) const
{
	return m_deviceLockStatus == DeviceLocked::Plugin && !m_deviceLockKey.isEmpty()
		&& m_deviceLockKey.first() == plugin->Guid();
}

// ----------------------------------------------------------------------------
// Language
// ----------------------------------------------------------------------------

QStringList SettingsWindow::languages() const
{
	QStringList names(tr("System default"));
	for (const Language & language : Languages)
		names << QString::fromLatin1(language.name);
	return names;
}

int SettingsWindow::currentLanguage() const
{
	// 0 is "System default", also for an unknown name
	int index = 1;
	for (const Language & language : Languages) {
		if (Settings::getLanguage() == QLatin1String(language.name))
			return index;
		++index;
	}
	return 0;
}

void SettingsWindow::setLanguage(int index)
{
	if (index == currentLanguage())
		return;
	loadTranslation(index > 0 ? languages().value(index) : Main::LanguageDefault);
}

void SettingsWindow::loadTranslation(const QString & language)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << language;

	// To add a language: add its .ts file to TRANSLATIONS in src.pro, translate
	// it with Qt Linguist, run lrelease, add the .qm file to
	// LightpackResources.qrc and the language to Languages above
	QString settingsLanguage = Main::LanguageDefault;
	QString locale = QLocale::system().name();
	for (const Language & known : Languages) {
		if (language == QLatin1String(known.name)) {
			settingsLanguage = language;
			locale = QLatin1String(known.locale);
			break;
		}
		if (language == Main::LanguageDefault && locale.left(3) == QLatin1String(known.locale).left(3))
			locale = QLatin1String(known.locale);
	}
	if (settingsLanguage != language)
		qWarning() << "Language" << language << "not found. Set to default" << Main::LanguageDefault;

	Settings::setLanguage(settingsLanguage);

	if (m_translator) {
		qApp->removeTranslator(m_translator);
		delete m_translator;
		m_translator = nullptr;
	}

	if (locale == QStringLiteral("en_EN") /* default no need to translate */) {
		DEBUG_LOW_LEVEL << "Translation removed, using default locale" << locale;
		return;
	}

	const QString pathToLocale = QStringLiteral(":/translations/%1").arg(locale);
	m_translator = new QTranslator(this);
	if (m_translator->load(pathToLocale)) {
		DEBUG_LOW_LEVEL << Q_FUNC_INFO << "Load translation for locale" << locale;
		qApp->installTranslator(m_translator);
	} else {
		qWarning() << "Fail load translation for locale" << locale << "pathToLocale" << pathToLocale;
	}
}

// ----------------------------------------------------------------------------
// Tray icon, panel and theme
// ----------------------------------------------------------------------------

void SettingsWindow::createTrayIcon()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;
	applyTheme(); // before anything is drawn with it
	connect(Settings::settingsSingleton(), &Settings::themeChanged, this, &SettingsWindow::applyTheme);
#if (QT_VERSION >= QT_VERSION_CHECK(6, 5, 0))
	connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &SettingsWindow::applyTheme);
#endif
	m_trayIcon = new SysTrayIcon();
	connect(m_trayIcon, &SysTrayIcon::quit, this, &SettingsWindow::quit);
	connect(m_trayIcon, &SysTrayIcon::backlightOn, this, &SettingsWindow::backlightOn);
	connect(m_trayIcon, &SysTrayIcon::backlightOff, this, &SettingsWindow::backlightOff);
	connect(m_trayIcon, &SysTrayIcon::profileSwitched, this, &SettingsWindow::profileSwitch);

	m_trayIcon->init();
	connect(this, &SettingsWindow::backlightStatusChanged, this, &SettingsWindow::updateTrayStatus);

	// The panel opens with a click on the tray icon
	m_panel = new Panel::MainPanel(this);
	m_panel->setPlugins(_plugins);
	m_panel->setBacklightOn(isBacklightOn());
	connect(this, &SettingsWindow::backlightStatusChanged, m_panel, [this](Backlight::Status) {
		m_panel->setBacklightOn(isBacklightOn());
		m_panel->updateStatus();
	});
	connect(m_trayIcon, &SysTrayIcon::togglePanel, m_panel, &Panel::MainPanel::toggleNear);
	connect(m_trayIcon, &SysTrayIcon::openPanel, m_panel, &Panel::MainPanel::showNear);
	connect(m_panel, &Panel::MainPanel::profileSwitchRequested, this, &SettingsWindow::profileSwitch);
	connect(m_panel, &Panel::MainPanel::quitRequested, this, &SettingsWindow::quit);
	connect(m_panel, &Panel::MainPanel::ledZonesRequested, this, &SettingsWindow::showLedWidgets);
	connect(m_panel, &Panel::MainPanel::ledZonesWhiteRequested, this, [this](bool white) {
		emit setColoredLedWidget(!white);
	});
#ifdef SOUNDVIZ_SUPPORT
	connect(m_panel, &Panel::MainPanel::soundVizListsRequested, this, [this]() {
		emit requestSoundVizDevices();
		emit requestSoundVizVisualizers();
	});
#endif
}

void SettingsWindow::applyTheme()
{
	const QString theme = Settings::getTheme();
	bool isLight = theme == Main::Theme::Light;
#if (QT_VERSION >= QT_VERSION_CHECK(6, 5, 0))
	if (theme == Main::Theme::System)
		isLight = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Light;
#endif
	PanelTheme::setLight(isLight);
	if (m_trayIcon)
		m_trayIcon->applyTheme();
	if (m_panel)
		m_panel->applyTheme();
}

// ----------------------------------------------------------------------------
// App
// ----------------------------------------------------------------------------

void SettingsWindow::setLoggingLevel(int level)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << level;

	// WARNING: Multithreading bug here with g_debugLevel
	g_debugLevel = level;

	Settings::setDebugLevel(level);
}

void SettingsWindow::openLogsFolder()
{
	const QString path = LogWriter::getLogsDir().absolutePath();
	if (!QFileInfo(path).isDir()) {
		qWarning() << Q_FUNC_INFO << "Logs directory does not exist:" << path;
		return;
	}
	openFolder(path);
}

bool SettingsWindow::isDeviceResponding() const
{
	return m_backlightStatus != Backlight::StatusDeviceError;
}

QString SettingsWindow::deviceFirmware() const
{
	return Settings::getConnectedDevice() == SupportedDevices::DeviceTypeLightpack ? m_deviceFirmware : QString();
}

void SettingsWindow::runSetupWizard()
{
	const QStringList args(QStringLiteral("--wizard"));
	QString cmdLine(QApplication::applicationFilePath());
#ifdef Q_OS_WIN
	cmdLine.prepend('"');
	cmdLine.append('"');
#endif
	QProcess::startDetached(cmdLine, args);

	quit();
}

bool SettingsWindow::isBacklightOn() const
{
	return m_backlightStatus != Backlight::StatusOff;
}

void SettingsWindow::setBacklightOn(bool on)
{
	if (on == isBacklightOn())
		return;
	if (on)
		backlightOn();
	else
		backlightOff();
}

void SettingsWindow::quit()
{
	if (LightpackApplication *app = getLightpackApp())
		app->prepareForShutdown();

	DEBUG_LOW_LEVEL << Q_FUNC_INFO << "trayIcon->hide();";

	if (m_trayIcon) {
		m_trayIcon->hide();
	}

	DEBUG_LOW_LEVEL << Q_FUNC_INFO << "QApplication::quit();";

	QApplication::quit();
}
