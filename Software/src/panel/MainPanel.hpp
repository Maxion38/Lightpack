/*
 * MainPanel.hpp
 *
 * The compact panel that opens above the tray icon: title bar (brightness,
 * profile, gear, close), a page area and three tabs (Plugins, Home, Settings).
 * It reads and writes everything through Settings, like the classic window.
 */

#pragma once

#include <QElapsedTimer>
#include <QWidget>

#ifdef SOUNDVIZ_SUPPORT
#include "SoundManagerBase.hpp"
#endif

class QButtonGroup;
class QStackedWidget;

namespace Panel
{
class BrightnessPopup;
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
	enum Page { PluginsPage = 0, HomePageIndex = 1, SettingsPage = 2 };

	explicit MainPanel(QWidget * parent = nullptr);

	HomePage * homePage() const { return m_home; }

public slots:
	// Opens the panel next to the tray icon, or closes it if it is open
	void toggleNear(const QRect & trayIconGeometry);
	void showNear(const QRect & trayIconGeometry);
	void showPage(int page);
	void updateFromSettings();
#ifdef SOUNDVIZ_SUPPORT
	void setSoundVizDevices(const QList<SoundManagerDeviceInfo> & devices, int recommended);
	void setSoundVizVisualizers(const QList<SoundManagerVisualizerInfo> & visualizers, int recommended);
#endif

signals:
	void profileSwitchRequested(const QString & profileName);
	void classicSettingsRequested();
	void ledZonesRequested(bool visible);
	void ledZonesWhiteRequested(bool white);
	void soundVizListsRequested();

protected:
	void paintEvent(QPaintEvent * event) override;
	void changeEvent(QEvent * event) override;
	void keyPressEvent(QKeyEvent * event) override;
	void hideEvent(QHideEvent * event) override;

private:
	QWidget * createTitleBar();
	QWidget * createNavBar();
	QWidget * createPlaceholderPage(const QString & title, const QString & note);
	void showProfileMenu();
	void showBrightnessPopup();
	void setBrightness(int value);
	void hideIfAppInactive();
	QRect innerRect() const;

	TextDropButton * m_profileButton = nullptr;
	IconButton * m_sunButton = nullptr;
	BrightnessPopup * m_brightnessPopup = nullptr;
	QStackedWidget * m_pages = nullptr;
	HomePage * m_home = nullptr;
	ScreenGrabbingBody * m_grabBody = nullptr;
	MoodLampBody * m_moodLampBody = nullptr;
	SoundVizBody * m_soundVizBody = nullptr;
	QButtonGroup * m_tabs = nullptr;
	QElapsedTimer m_sinceAutoHide;
};

}
