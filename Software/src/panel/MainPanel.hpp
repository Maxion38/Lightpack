/*
 * MainPanel.hpp
 *
 * The compact panel that opens above the tray icon: title bar (brightness,
 * profile, gear, close), a page area and three tabs (Plugins, Home, Settings).
 * It reads and writes everything through Settings.
 */

#pragma once

#include <QElapsedTimer>
#include <QWidget>

#ifdef SOUNDVIZ_SUPPORT
#include "SoundManagerBase.hpp"
#endif

class QButtonGroup;
class Plugin;
class QStackedWidget;
class QTimer;

namespace Panel
{
class AmbianceBody;
class AppPage;
class BrightnessPopup;
class PanelController;
class PluginsPage;
class SettingsPage;
class HomePage;
class IconButton;
class MoodLampBody;
class ScreenGrabbingBody;
class SoundVizBody;
class NavTabButton;
class TextDropButton;

class MainPanel : public QWidget
{
	Q_OBJECT
public:
	enum Page { PluginsTab = 0, HomeTab = 1, SettingsTab = 2, AppTab = 3 };

	explicit MainPanel(PanelController * controller, QWidget * parent = nullptr);

	HomePage * homePage() const { return m_home; }

public slots:
	// Opens the panel next to the tray icon, or closes it if it is open
	void toggleNear(const QRect & trayIconGeometry);
	void showNear(const QRect & trayIconGeometry);
	void showPage(int page);
	void updateFromSettings();
	void setPlugins(const QList<Plugin *> & plugins);
	void setBacklightOn(bool on);
	void applyTheme(); // after PanelTheme::setLight()
	void setVirtualLedColors(const QList<QRgb> & colors);
	void updateStatus(); // frame rate, who controls the LEDs, API errors
#ifdef SOUNDVIZ_SUPPORT
	void setSoundVizDevices(const QList<SoundManagerDeviceInfo> & devices, int recommended);
	void setSoundVizVisualizers(const QList<SoundManagerVisualizerInfo> & visualizers, int recommended);
#endif

signals:
	void profileSwitchRequested(const QString & profileName);
	void quitRequested();
	void ledZonesRequested(bool visible);
	void ledZonesWhiteRequested(bool white);
	void soundVizListsRequested();

protected:
	void paintEvent(QPaintEvent * event) override;
	void changeEvent(QEvent * event) override;
	void keyPressEvent(QKeyEvent * event) override;
	void hideEvent(QHideEvent * event) override;
	void closeEvent(QCloseEvent * event) override;
	bool eventFilter(QObject * watched, QEvent * event) override;

private:
	QWidget * createTitleBar();
	QWidget * createNavBar();
	void showProfileMenu();
	void saveAsNewProfile();
	void updateProfileButton();
	void showBrightnessPopup();
	void setBrightness(int value);
	void updateSunButton();
	void hideIfAppInactive();
	QRect innerRect() const;

	TextDropButton * m_profileButton = nullptr;
	IconButton * m_undoButton = nullptr;
	IconButton * m_sunButton = nullptr;
	BrightnessPopup * m_brightnessPopup = nullptr;
	QStackedWidget * m_pages = nullptr;
	HomePage * m_home = nullptr;
	ScreenGrabbingBody * m_grabBody = nullptr;
	MoodLampBody * m_moodLampBody = nullptr;
	AmbianceBody * m_ambianceBody = nullptr;
	SoundVizBody * m_soundVizBody = nullptr;
	QButtonGroup * m_tabs = nullptr;
	PanelController * m_controller = nullptr;
	PluginsPage * m_pluginsPage = nullptr;
	SettingsPage * m_settingsPage = nullptr;
	AppPage * m_appPage = nullptr;
	QElapsedTimer m_sinceAutoHide;
	QTimer * m_brightnessHideTimer = nullptr;
	bool m_backlightOn = true;
};

}
