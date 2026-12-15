/*
 * MainPanel.cpp
 */

#include "MainPanel.hpp"

#include <QApplication>
#include <QButtonGroup>
#include <QGridLayout>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QVBoxLayout>

#include "AmbianceBody.hpp"
#include "ProfileNameDialog.hpp"
#include "HomePage.hpp"
#include "ModeBodies.hpp"
#include "Pages.hpp"
#include "PanelTheme.hpp"
#include "PanelWidgets.hpp"
#include "PanelController.hpp"
#include "Settings.hpp"

using namespace SettingsScope;

namespace Panel
{
using namespace PanelTheme;

namespace
{
	// A click on the tray icon first deactivates (and hides) the panel, then
	// arrives as "toggle": ignore it so that the click closes the panel.
	constexpr qint64 ReopenGuardMs = 350;
}

MainPanel::MainPanel(PanelController * controller, QWidget * parent)
	: QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::NoDropShadowWindowHint)
{
	m_controller = controller;
	setObjectName(QStringLiteral("mainPanel"));
	setAttribute(Qt::WA_TranslucentBackground);
	setWindowTitle(QStringLiteral("Prismatik"));
	setFixedSize(PanelWidth + 2 * ShadowMargin, PanelHeight + 2 * ShadowMargin);
	setStyleSheet(PanelTheme::styleSheet());

	auto * layout = new QVBoxLayout(this);
	layout->setContentsMargins(ShadowMargin, ShadowMargin, ShadowMargin, ShadowMargin);
	layout->setSpacing(0);

	layout->addWidget(createTitleBar());

	m_pages = new QStackedWidget(this);
	m_pages->setObjectName(QStringLiteral("pages"));
	m_pluginsPage = new PluginsPage(m_controller, m_pages);
	m_pages->addWidget(m_pluginsPage);
	m_home = new HomePage(m_pages);
	m_pages->addWidget(m_home);
	connect(m_home, &HomePage::saveAsNewProfileRequested, this, &MainPanel::saveAsNewProfile);

	m_grabBody = new ScreenGrabbingBody(m_home);
	m_home->setModeBody(Lightpack::AmbilightMode, m_grabBody);
	connect(m_grabBody, &ScreenGrabbingBody::ledZonesRequested, this, &MainPanel::ledZonesRequested);
	connect(m_grabBody, &ScreenGrabbingBody::ledZonesWhiteRequested, this, &MainPanel::ledZonesWhiteRequested);
	m_moodLampBody = new MoodLampBody(m_home);
	m_home->setModeBody(Lightpack::MoodLampMode, m_moodLampBody);
	m_ambianceBody = new AmbianceBody(m_home);
	m_home->setModeBody(Lightpack::AmbianceMode, m_ambianceBody);
#ifdef SOUNDVIZ_SUPPORT
	m_soundVizBody = new SoundVizBody(m_home);
	m_home->setModeBody(Lightpack::SoundVisualizeMode, m_soundVizBody);
	connect(m_soundVizBody, &SoundVizBody::listsRequested, this, &MainPanel::soundVizListsRequested);
#endif
	m_settingsPage = new SettingsPage(m_controller, m_pages);
	m_pages->addWidget(m_settingsPage);
	m_appPage = new AppPage(m_controller, m_pages);
	m_pages->addWidget(m_appPage);
	layout->addWidget(m_pages, 1);

	layout->addWidget(createNavBar());

	m_brightnessPopup = new BrightnessPopup(this);
	m_brightnessPopup->installEventFilter(this);
	connect(m_brightnessPopup, &BrightnessPopup::valueChanged, this, &MainPanel::setBrightness);
	m_brightnessHideTimer = new QTimer(this);
	m_brightnessHideTimer->setSingleShot(true);
	m_brightnessHideTimer->setInterval(350);
	connect(m_brightnessHideTimer, &QTimer::timeout, this, [this]() {
		// Keep it while the pointer is on the sun or the slider, or dragging
		if (m_sunButton->underMouse() || m_brightnessPopup->underMouse() || m_brightnessPopup->isSliderDown())
			m_brightnessHideTimer->start();
		else
			m_brightnessPopup->hide();
	});

	const Settings * settings = Settings::settingsSingleton();
	connect(settings, &Settings::currentProfileInited, this, &MainPanel::updateFromSettings);
	connect(settings, &Settings::currentProfileNameChanged, this, &MainPanel::updateFromSettings);
	connect(settings, &Settings::currentProfileModifiedChanged, this, &MainPanel::updateProfileButton);
	connect(settings, &Settings::deviceBrightnessChanged, this, [this](int value) {
		m_brightnessPopup->setValue(value);
		updateSunButton();
	});

	showPage(HomeTab);
	updateFromSettings();
}

QWidget * MainPanel::createTitleBar()
{
	auto * bar = new QWidget(this);
	bar->setObjectName(QStringLiteral("titleBar"));
	bar->setFixedHeight(TitleBarHeight);

	auto * grid = new QGridLayout(bar);
	grid->setContentsMargins(10, 0, 10, 0);
	grid->setHorizontalSpacing(0);

	auto * left = new QHBoxLayout();
	left->setSpacing(2);
	m_sunButton = new IconButton(Icon::Sun, 22, bar);
	m_sunButton->setIconColor(&sun);
	// A click turns the lights on or off. Hovering the sun shows the brightness
	// slider (not the moon: the lights are off).
	connect(m_sunButton, &IconButton::clicked, this, [this]() { m_controller->setBacklightOn(!m_backlightOn); });
	m_sunButton->installEventFilter(this);
	connect(m_sunButton, &IconButton::wheelSteps, this, [this](int steps) {
		if (!m_backlightOn)
			return;
		setBrightness(qBound(0, Settings::getDeviceBrightness() + steps * 5, 100));
	});
	m_profileButton = new TextDropButton(bar);
	connect(m_profileButton, &TextDropButton::clicked, this, &MainPanel::showProfileMenu);
	left->addWidget(m_sunButton);
	m_undoButton = new IconButton(Icon::Undo, 15, bar);
	m_undoButton->setFixedSize(20, 26); // narrow, to sit close to the name
	m_undoButton->setIconColor(&textSecondary); // like the profile's name and chevron
	m_undoButton->setVisible(false);
	connect(m_undoButton, &IconButton::clicked, this, []() { Settings::undoCurrentProfileChanges(); });
	auto * profile = new QHBoxLayout();
	profile->setSpacing(0);
	profile->addWidget(m_undoButton);
	profile->addWidget(m_profileButton);
	left->addLayout(profile);
	left->addStretch(1);

	auto * title = new QLabel(QStringLiteral("Prismatik"), bar);
	title->setObjectName(QStringLiteral("panelTitle"));
	title->setAlignment(Qt::AlignCenter);

	auto * right = new QHBoxLayout();
	right->setSpacing(2);
	right->addStretch(1);
	auto * gear = new IconButton(Icon::Gear, 18, bar);
	gear->setToolTip(tr("App & device"));
	connect(gear, &IconButton::clicked, this, [this]() {
		// The gear toggles the "App & device" page; back to Home when it is open
		showPage(m_pages->currentIndex() == AppTab ? HomeTab : AppTab);
	});
	auto * close = new IconButton(Icon::Close, 18, bar);
	close->setToolTip(tr("Close"));
	connect(close, &IconButton::clicked, this, &MainPanel::hide);
	right->addWidget(gear);
	right->addWidget(close);

	grid->addLayout(left, 0, 0);
	grid->addWidget(title, 0, 1);
	grid->addLayout(right, 0, 2);
	grid->setColumnStretch(0, 1);
	grid->setColumnStretch(2, 1);
	return bar;
}

QWidget * MainPanel::createNavBar()
{
	auto * bar = new QWidget(this);
	bar->setObjectName(QStringLiteral("navBar"));
	bar->setFixedHeight(NavBarHeight);

	auto * layout = new QHBoxLayout(bar);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(28);
	layout->addStretch(1);

	m_tabs = new QButtonGroup(this);
	m_tabs->setExclusive(true);
	const struct { Icon icon; QString tip; int page; } tabs[] = {
		{ Icon::Puzzle, tr("Plugins"), PluginsTab },
		{ Icon::Monitor, tr("Home"), HomeTab },
		{ Icon::Sliders, tr("Settings"), SettingsTab },
	};
	for (const auto & tab : tabs) {
		auto * button = new NavTabButton(tab.icon, tab.tip, bar);
		m_tabs->addButton(button, tab.page);
		layout->addWidget(button);
	}
	layout->addStretch(1);
	connect(m_tabs, &QButtonGroup::idClicked, this, &MainPanel::showPage);
	return bar;
}

void MainPanel::showPage(int page)
{
	if (page == AppTab)
		m_appPage->updateFromSettings(); // refresh the device status
	m_pages->setCurrentIndex(page);
	if (QAbstractButton * button = m_tabs->button(page)) {
		button->setChecked(true);
	} else if (QAbstractButton * checked = m_tabs->checkedButton()) {
		// A page without a tab (App & device): no tab is highlighted
		m_tabs->setExclusive(false);
		checked->setChecked(false);
		m_tabs->setExclusive(true);
	}
}

void MainPanel::updateFromSettings()
{
	updateProfileButton();
	const int brightness = Settings::getDeviceBrightness();
	m_brightnessPopup->setValue(brightness);
	updateSunButton();
	m_home->updateFromSettings();
	m_grabBody->updateFromSettings();
	m_moodLampBody->updateFromSettings();
	m_ambianceBody->updateFromSettings();
#ifdef SOUNDVIZ_SUPPORT
	m_soundVizBody->updateFromSettings();
#endif
	m_settingsPage->updateFromSettings();
	m_appPage->updateFromSettings();
}

void MainPanel::updateProfileButton()
{
	const QString name = Settings::getCurrentProfileName();
	const bool isModified = Settings::isCurrentProfileModified();
	// Short enough to leave room for the undo button and the title
	const QString shown = m_profileButton->fontMetrics().elidedText(name, Qt::ElideRight, 78);
	m_profileButton->setText(shown);
	m_profileButton->setFixedSize(m_profileButton->sizeHint());
	m_profileButton->setToolTip(tr("%1. Click to switch profile").arg(name));
	m_undoButton->setToolTip(tr("Undo the changes made to \"%1\"").arg(name));
	m_undoButton->setVisible(isModified);
}

void MainPanel::saveAsNewProfile()
{
	ProfileNameDialog dialog;
	const bool accepted = dialog.exec() == QDialog::Accepted;
	if (accepted) {
		m_controller->createProfile(); // a copy of the current one
		m_controller->renameCurrentProfile(dialog.name());
		updateFromSettings();
	}
	raise();
	activateWindow();
}

void MainPanel::setPlugins(const QList<Plugin *> & plugins)
{
	m_pluginsPage->setPlugins(plugins);
}

#ifdef SOUNDVIZ_SUPPORT
void MainPanel::setSoundVizDevices(const QList<SoundManagerDeviceInfo> & devices, int recommended)
{
	m_soundVizBody->setDevices(devices, recommended);
}

void MainPanel::setSoundVizVisualizers(const QList<SoundManagerVisualizerInfo> & visualizers, int recommended)
{
	m_soundVizBody->setVisualizers(visualizers, recommended);
}
#endif

void MainPanel::setBacklightOn(bool on)
{
	m_backlightOn = on;
	updateSunButton();
	if (!on)
		m_brightnessPopup->hide();
	else if (isVisible() && m_sunButton->underMouse())
		showBrightnessPopup();
}

void MainPanel::applyTheme()
{
	setStyleSheet(PanelTheme::styleSheet());
	update();
	for (QWidget * child : findChildren<QWidget *>())
		child->update();
}

void MainPanel::updateStatus()
{
	m_appPage->updateStatus();
	m_pluginsPage->updateStatus();
}

void MainPanel::updateSunButton()
{
	m_sunButton->setIconKind(m_backlightOn ? Icon::Sun : Icon::Moon);
	m_sunButton->setIconColor(m_backlightOn ? &sun : &moon);
	m_brightnessPopup->setToolTip(tr("Click the sun to turn the lights off"));
	m_sunButton->setToolTip(m_backlightOn ? QString() : tr("Lights off. Click to turn them on"));
}

bool MainPanel::eventFilter(QObject * watched, QEvent * event)
{
	if (watched == m_sunButton || watched == m_brightnessPopup) {
		if (event->type() == QEvent::Enter) {
			m_brightnessHideTimer->stop();
			if (m_backlightOn && !m_brightnessPopup->isVisible())
				showBrightnessPopup();
		} else if (event->type() == QEvent::Leave) {
			m_brightnessHideTimer->start();
		}
	}
	return QWidget::eventFilter(watched, event);
}

void MainPanel::setBrightness(int value)
{
	if (value != Settings::getDeviceBrightness())
		Settings::setDeviceBrightness(value);
}

void MainPanel::showBrightnessPopup()
{
	m_brightnessPopup->setValue(Settings::getDeviceBrightness());
	const QPoint anchor = m_sunButton->mapTo(this, QPoint(m_sunButton->width() + 2, m_sunButton->height() / 2));
	m_brightnessPopup->showAt(anchor);
}

void MainPanel::showProfileMenu()
{
	QMenu menu(this);
	roundMenu(&menu);
	menu.setObjectName(QStringLiteral("panelMenu"));
	const QString current = Settings::getCurrentProfileName();
	for (const QString & name : Settings::findAllProfiles()) {
		QAction * action = menu.addAction(name);
		action->setCheckable(true);
		action->setChecked(name == current);
	}
	QAction * chosen = menu.exec(m_profileButton->mapToGlobal(QPoint(0, m_profileButton->height() + 2)));
	if (chosen && chosen->text() != current)
		emit profileSwitchRequested(chosen->text());
}

// ------------------------------------------------------------- show / hide

void MainPanel::toggleNear(const QRect & trayIconGeometry)
{
	if (isVisible()) {
		hide();
		return;
	}
	if (m_sinceAutoHide.isValid() && m_sinceAutoHide.elapsed() < ReopenGuardMs)
		return;
	showNear(trayIconGeometry);
}

void MainPanel::showNear(const QRect & trayIconGeometry)
{
	QScreen * screen = trayIconGeometry.isValid() ? QGuiApplication::screenAt(trayIconGeometry.center()) : nullptr;
	if (!screen)
		screen = QGuiApplication::primaryScreen();
	const QRect avail = screen->availableGeometry();

	// Sit in the corner of the work area closest to the tray icon (taskbar
	// may be at any edge); the transparent shadow margin gives the gap.
	const QPoint anchor = trayIconGeometry.isValid() ? trayIconGeometry.center() : avail.bottomRight();
	const int x = anchor.x() > avail.center().x() ? avail.right() - width() + 1 : avail.left();
	const int y = anchor.y() > avail.center().y() ? avail.bottom() - height() + 1 : avail.top();
	move(x, y);

	updateFromSettings();
	show();
	raise();
	activateWindow();
}

void MainPanel::changeEvent(QEvent * event)
{
	if (event->type() == QEvent::ActivationChange && isVisible() && !isActiveWindow()) {
		// Decide once the new active window is known
		QTimer::singleShot(0, this, &MainPanel::hideIfAppInactive);
	}
	QWidget::changeEvent(event);
}

void MainPanel::hideIfAppInactive()
{
	// Like the Windows flyouts, clicking in another application closes the
	// panel. Our own windows (color picker, LED zones, menus) keep it open.
	if (!isVisible() || !QSystemTrayIcon::isSystemTrayAvailable() // could not be opened again
			|| QApplication::activeWindow() || QApplication::activePopupWidget()
			|| QApplication::activeModalWidget())
		return;
	hide();
	m_sinceAutoHide.start();
}

void MainPanel::hideEvent(QHideEvent * event)
{
	// Zones are only meant to be adjusted while the panel is open
	m_grabBody->hideLedZones();
	m_brightnessPopup->hide();
	QWidget::hideEvent(event);
}

void MainPanel::closeEvent(QCloseEvent * event)
{
	QWidget::closeEvent(event);
	// Without a tray icon, closing the panel (Alt+F4) is the way to quit
	if (!QSystemTrayIcon::isSystemTrayAvailable())
		emit quitRequested();
}

void MainPanel::setVirtualLedColors(const QList<QRgb> & colors)
{
	m_appPage->setVirtualLedColors(colors);
}

void MainPanel::keyPressEvent(QKeyEvent * event)
{
	if (event->key() == Qt::Key_Escape && QSystemTrayIcon::isSystemTrayAvailable()) {
		hide();
		return;
	}
	QWidget::keyPressEvent(event);
}

// ----------------------------------------------------------------- painting

QRect MainPanel::innerRect() const
{
	return rect().adjusted(ShadowMargin, ShadowMargin, -ShadowMargin, -ShadowMargin);
}

void MainPanel::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QRectF inner = innerRect();

	// soft shadow
	p.setPen(Qt::NoPen);
	for (int i = ShadowMargin; i > 0; --i) {
		const double alpha = 34.0 * (1.0 - double(i) / ShadowMargin) * (1.0 - double(i) / ShadowMargin);
		p.setBrush(QColor(0, 0, 0, int(alpha)));
		p.drawRoundedRect(inner.adjusted(-i, -i + 3, i, i + 3), CornerRadius + i, CornerRadius + i);
	}

	QPainterPath clip;
	clip.addRoundedRect(inner, CornerRadius, CornerRadius);
	p.setClipPath(clip);
	p.fillRect(inner, body());
	p.fillRect(QRectF(inner.left(), inner.top(), inner.width(), TitleBarHeight), titleBar());
	p.fillRect(QRectF(inner.left(), inner.bottom() - NavBarHeight + 1, inner.width(), NavBarHeight), navBar());
	p.setClipping(false);

	p.setPen(QPen(PanelTheme::grey(0x34), 1));
	p.setBrush(Qt::NoBrush);
	p.drawRoundedRect(inner.adjusted(0.5, 0.5, -0.5, -0.5), CornerRadius, CornerRadius);
}

}
