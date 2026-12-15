/*
 * Pages.cpp
 */

#include "Pages.hpp"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QProcess>
#include <QPushButton>
#include <QStyle>
#include <QTextDocumentFragment>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>
#include <QtMath>

#include "Plugin.hpp"
#include "Settings.hpp"
#include "AboutDialog.hpp"
#include "PanelController.hpp"
#include "debug.h"
#include "version.h"

using namespace SettingsScope;

namespace Panel
{
using namespace PanelTheme;

// ================================================================= Settings

SettingsPage::SettingsPage(PanelController * controller, QWidget * parent)
	: ModeBody(parent), m_controller(controller)
{
	QVBoxLayout * layout = contentLayout();
	layout->setContentsMargins(ContentSideMargin, 30, ContentSideMargin - 6, 24);

	addSection(layout, tr("Brightness"), true);
	m_brightness = new SliderRow(tr("Overall brightness"), SettingsScope::Profile::Device::BrightnessMin,
								 SettingsScope::Profile::Device::BrightnessMax, this);
	layout->addWidget(m_brightness);
	m_brightnessCap = new SliderRow(tr("Brightness cap"), SettingsScope::Profile::Device::BrightnessCapMin,
									SettingsScope::Profile::Device::BrightnessCapMax, this);
	layout->addWidget(m_brightnessCap);
	m_gamma = new SliderRow(tr("Gamma"), 5, 1000, this);
	m_gamma->setValueFormatter([](int v) { return QString::number(v / 100.0, 'f', 2); });
	layout->addWidget(m_gamma);
	m_dithering = new ToggleSwitch(tr("Smooth dim colors (dithering)"), this);
	layout->addWidget(m_dithering);

	addSection(layout, tr("Keep lights on"));
	m_afterExit = new ToggleSwitch(tr("After closing Prismatik"), this);
	m_afterScreenOff = new ToggleSwitch(tr("When the display sleeps"), this);
	m_afterLock = new ToggleSwitch(tr("When the computer is locked"), this);
	m_afterSuspend = new ToggleSwitch(tr("When the system suspends"), this);
	layout->addWidget(m_afterExit);
	layout->addWidget(m_afterScreenOff);
	layout->addWidget(m_afterLock);
	layout->addWidget(m_afterSuspend);

	layout->addSpacing(10);
	auto * wizard = new LinkButton(tr("Run setup wizard"), this);
	wizard->setFixedSize(wizard->sizeHint());
	wizard->setToolTip(tr("Set up the device and the position of each LED. Prismatik restarts into the wizard."));
	layout->addWidget(wizard, 0, Qt::AlignHCenter);

	QVBoxLayout * more = addMoreOptions();
	addSection(more, tr("Device"));
	m_sendOnlyChanges = new ToggleSwitch(tr("Send colors only when they change"), this);
	more->addWidget(m_sendOnlyChanges);
	more->addWidget(makeHint(tr("Turn off if your LEDs switch off by themselves after a while (some Adalight sketches do)."), this));

	// Settings that only exist on Lightpack hardware
	m_lightpackOptions = new QWidget(this);
	auto * lp = new QVBoxLayout(m_lightpackOptions);
	lp->setContentsMargins(0, 0, 0, 0);
	lp->setSpacing(more->spacing());
	m_smooth = new SliderRow(tr("Smoothing"), SettingsScope::Profile::Device::SmoothMin,
							 SettingsScope::Profile::Device::SmoothMax, m_lightpackOptions);
	lp->addWidget(m_smooth);
	lp->addWidget(makeHint(tr("Softens color changes. Lower is more reactive."), m_lightpackOptions));
	m_colorDepth = new SliderRow(tr("Color depth"), SettingsScope::Profile::Device::ColorDepthMin,
								 SettingsScope::Profile::Device::ColorDepthMax, m_lightpackOptions);
	lp->addWidget(m_colorDepth);
	m_refreshDelay = new SliderRow(tr("Refresh delay"), SettingsScope::Profile::Device::RefreshDelayMin,
								   SettingsScope::Profile::Device::RefreshDelayMax, m_lightpackOptions);
	lp->addWidget(m_refreshDelay);
	lp->addWidget(makeHint(tr("Color depth and refresh delay apply to Lightpack 5 and older."), m_lightpackOptions));
	m_usbPowerLed = new ToggleSwitch(tr("Turn off the USB power LED"), m_lightpackOptions);
	lp->addWidget(m_usbPowerLed);
	m_ping = new ToggleSwitch(tr("Check the device every second"), m_lightpackOptions);
	lp->addWidget(m_ping);
	more->addWidget(m_lightpackOptions);
	layout->addStretch(1);

	connect(m_brightness, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setDeviceBrightness(v);
	});
	connect(Settings::settingsSingleton(), &Settings::deviceBrightnessChanged, this, [this](int v) {
		m_brightness->setValue(v);
	});
	connect(m_brightnessCap, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setDeviceBrightnessCap(v);
	});
	connect(m_gamma, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setDeviceGamma(v / 100.0);
	});
	connect(m_dithering, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setDeviceDitheringEnabled(on);
	});
	connect(m_afterExit, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setKeepLightsOnAfterExit(on);
	});
	connect(m_afterScreenOff, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setKeepLightsOnAfterScreenOff(on);
	});
	connect(m_afterLock, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setKeepLightsOnAfterLock(on);
	});
	connect(m_afterSuspend, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setKeepLightsOnAfterSuspend(on);
	});
	connect(wizard, &LinkButton::clicked, this, [this]() { m_controller->runSetupWizard(); });
	connect(m_sendOnlyChanges, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setSendDataOnlyIfColorsChanges(on);
	});
	connect(m_smooth, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setDeviceSmooth(v);
	});
	connect(m_colorDepth, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setDeviceColorDepth(v);
	});
	connect(m_refreshDelay, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setDeviceRefreshDelay(v);
	});
	connect(m_usbPowerLed, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setDeviceUsbPowerLedDisabled(on);
	});
	connect(m_ping, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setPingDeviceEverySecond(on);
	});

	updateFromSettings();
}

void SettingsPage::updateFromSettings()
{
	m_updating = true;
	m_brightness->setValue(Settings::getDeviceBrightness());
	m_brightnessCap->setValue(Settings::getDeviceBrightnessCap());
	m_gamma->setValue(qRound(Settings::getDeviceGamma() * 100));
	m_dithering->setChecked(Settings::isDeviceDitheringEnabled());
	m_afterExit->setChecked(Settings::isKeepLightsOnAfterExit());
	m_afterScreenOff->setChecked(Settings::isKeepLightsOnAfterScreenOff());
	m_afterLock->setChecked(Settings::isKeepLightsOnAfterLock());
	m_afterSuspend->setChecked(Settings::isKeepLightsOnAfterSuspend());
	m_sendOnlyChanges->setChecked(Settings::isSendDataOnlyIfColorsChanges());
	m_lightpackOptions->setVisible(Settings::getConnectedDevice() == SupportedDevices::DeviceTypeLightpack);
	m_smooth->setValue(Settings::getDeviceSmooth());
	m_colorDepth->setValue(Settings::getDeviceColorDepth());
	m_refreshDelay->setValue(Settings::getDeviceRefreshDelay());
	m_usbPowerLed->setChecked(Settings::isDeviceUsbPowerLedDisabled());
	m_ping->setChecked(Settings::isPingDeviceEverySecond());
	m_updating = false;
}

// ================================================================== Plugins

namespace
{
	constexpr int CardRadius = 12;
	constexpr int HandleWidth = 30;

	QString pluginSummary(const Plugin * plugin)
	{
		// Descriptions are often HTML; show the first line as plain text
		const QString text = QTextDocumentFragment::fromHtml(plugin->Description()).toPlainText().trimmed();
		return text.section(QLatin1Char('\n'), 0, 0);
	}
}

PluginCard::PluginCard(Plugin * plugin, QWidget * parent)
	: QWidget(parent), m_plugin(plugin)
{
	setFixedHeight(80);
	QString tip = QTextDocumentFragment::fromHtml(plugin->Description()).toPlainText().trimmed();
	if (!plugin->Author().isEmpty())
		tip += (tip.isEmpty() ? QString() : QStringLiteral("\n\n")) + tr("By %1").arg(plugin->Author());
	setToolTip(tip);
	m_toggle = new ToggleSwitch(QString(), this);
	m_toggle->setChecked(plugin->isEnabled());
	m_toggle->setToolTip(tr("Run this plugin"));
	m_toggle->setFixedSize(m_toggle->sizeHint());
	auto * layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 16, 0);
	layout->addStretch(1);
	layout->addWidget(m_toggle);
	connect(plugin, &Plugin::stateChanged, this, qOverload<>(&QWidget::update));
	connect(m_toggle, &ToggleSwitch::toggled, this, [this](bool on) {
		emit enabledToggled(m_plugin, on);
		update();
	});
}

void PluginCard::setInControl(bool inControl)
{
	if (m_inControl == inControl)
		return;
	m_inControl = inControl;
	update();
}

QRect PluginCard::handleRect() const
{
	return QRect(0, 0, HandleWidth, height());
}

void PluginCard::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const bool enabled = m_toggle->isChecked();
	p.setPen(QPen(m_dragging ? PanelTheme::grey(0x55) : cardBorder(), 1));
	p.setBrush(m_dragging ? controlHover() : control());
	p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), CardRadius, CardRadius);

	// drag handle: two columns of three dots
	p.setPen(Qt::NoPen);
	p.setBrush(PanelTheme::grey(0x6a));
	for (int col = 0; col < 2; ++col)
		for (int row = 0; row < 3; ++row)
			p.drawEllipse(QPointF(14 + col * 6, height() / 2.0 - 6 + row * 6), 1.4, 1.4);

	// icon
	constexpr int iconSize = 38;
	const QRect iconRect(HandleWidth + 4, (height() - iconSize) / 2, iconSize, iconSize);
	const QPixmap icon = m_plugin->Icon().pixmap(iconSize, iconSize, enabled ? QIcon::Normal : QIcon::Disabled);
	p.drawPixmap(iconRect, icon);

	// texts
	const int x = iconRect.right() + 14;
	const int textWidth = width() - x - 56;
	QFont nameFont = font();
	nameFont.setPointSizeF(font().pointSizeF() + 0.5);
	QFont smallFont = font();
	smallFont.setPointSizeF(font().pointSizeF() - 1);
	const QFontMetrics nameMetrics(nameFont);
	const QFontMetrics smallMetrics(smallFont);

	int y = 14;
	p.setFont(nameFont);
	p.setPen(enabled ? PanelTheme::text() : textSecondary());
	p.drawText(QRect(x, y, textWidth, nameMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
			   nameMetrics.elidedText(m_plugin->Name(), Qt::ElideRight, textWidth));
	y += nameMetrics.height() + 1;

	p.setFont(smallFont);
	p.setPen(enabled ? PanelTheme::grey(0xb0) : textSecondary());
	p.drawText(QRect(x, y, textWidth, smallMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
			   smallMetrics.elidedText(pluginSummary(m_plugin), Qt::ElideRight, textWidth));
	y += smallMetrics.height() + 2;

	const bool running = m_plugin->state() == QProcess::Running;
	const bool starting = m_plugin->state() == QProcess::Starting;
	QString status = m_inControl ? tr("Controls the LEDs") : running ? tr("Running") : starting ? tr("Starting") : tr("Stopped");
	if (!m_plugin->Version().isEmpty())
		status += QStringLiteral(" · v") + m_plugin->Version();
	if (!m_plugin->Author().isEmpty())
		status += QStringLiteral(" · ") + tr("by %1").arg(m_plugin->Author());
	p.setPen(Qt::NoPen);
	p.setBrush(running ? PanelTheme::running() : PanelTheme::grey(0x70));
	p.drawEllipse(QPointF(x + 3, y + smallMetrics.height() / 2.0), 3, 3);
	p.setPen(textSecondary());
	p.drawText(QRect(x + 12, y, textWidth - 12, smallMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
			   smallMetrics.elidedText(status, Qt::ElideRight, textWidth - 12));
}

void PluginCard::mousePressEvent(QMouseEvent * event)
{
	if (event->button() == Qt::LeftButton && handleRect().contains(event->position().toPoint())) {
		m_dragging = true;
		setCursor(Qt::ClosedHandCursor);
		raise();
		update();
		return;
	}
	QWidget::mousePressEvent(event);
}

void PluginCard::mouseMoveEvent(QMouseEvent * event)
{
	if (m_dragging) {
		emit dragMoved(this, event->globalPosition().toPoint().y());
		return;
	}
	setCursor(handleRect().contains(event->position().toPoint()) ? Qt::OpenHandCursor : Qt::ArrowCursor);
	QWidget::mouseMoveEvent(event);
}

void PluginCard::mouseReleaseEvent(QMouseEvent * event)
{
	if (m_dragging) {
		m_dragging = false;
		setCursor(Qt::OpenHandCursor);
		update();
		emit dragFinished();
		return;
	}
	QWidget::mouseReleaseEvent(event);
}

PluginsPage::PluginsPage(PanelController * controller, QWidget * parent)
	: ModeBody(parent), m_controller(controller)
{
	QVBoxLayout * layout = contentLayout();
	layout->setContentsMargins(ContentSideMargin, 30, ContentSideMargin - 6, 24);
	addSection(layout, tr("Plugins"), true);
	layout->addWidget(makeHint(tr("Plugins higher in the list take priority over the LEDs. Drag them by their handle to reorder."), this));

	m_list = new QVBoxLayout();
	m_list->setSpacing(10);
	layout->addLayout(m_list);
	m_empty = makeHint(tr("No plugins yet. Put a plugin's folder in the plugins folder, then reload."), this);
	m_empty->setAlignment(Qt::AlignHCenter);
	layout->addWidget(m_empty);
	layout->addStretch(1);

	auto * links = new QHBoxLayout();
	links->setSpacing(6);
	links->addStretch(1);
	auto * reload = new LinkButton(tr("Reload plugins"), this);
	reload->setFixedSize(reload->sizeHint());
	auto * dot = new QLabel(QStringLiteral("·"), this);
	dot->setObjectName(QStringLiteral("hint"));
	auto * open = new LinkButton(tr("Open plugins folder"), this);
	open->setFixedSize(open->sizeHint());
	links->addWidget(reload);
	links->addWidget(dot);
	links->addWidget(open);
	links->addStretch(1);
	layout->addLayout(links);

	connect(reload, &LinkButton::clicked, this, [this]() {
		setPlugins({}); // the plugin objects are about to be deleted
		m_controller->reloadAllPlugins();
	});
	connect(open, &LinkButton::clicked, this, [this]() { m_controller->openPluginsFolder(); });
}

void PluginsPage::updateFromSettings()
{
	setPlugins(m_controller->plugins());
}

void PluginsPage::setPlugins(const QList<Plugin *> & plugins)
{
	for (PluginCard * card : std::as_const(m_cards)) {
		m_list->removeWidget(card);
		card->deleteLater();
	}
	m_cards.clear();
	for (Plugin * plugin : plugins) {
		auto * card = new PluginCard(plugin, this);
		connect(card, &PluginCard::enabledToggled, this, [this](Plugin * p, bool on) {
			m_controller->setPluginEnabled(p, on);
		});
		connect(card, &PluginCard::dragMoved, this, &PluginsPage::moveCard);
		connect(card, &PluginCard::dragFinished, this, [this]() {
			QList<Plugin *> order;
			for (PluginCard * c : std::as_const(m_cards))
				order << c->plugin();
			m_controller->setPluginOrder(order);
		});
		m_cards << card;
		m_list->addWidget(card);
	}
	m_empty->setVisible(plugins.isEmpty());
	updateStatus();
}

void PluginsPage::updateStatus()
{
	for (PluginCard * card : std::as_const(m_cards))
		card->setInControl(m_controller->isPluginInControl(card->plugin()));
}

void PluginsPage::moveCard(PluginCard * card, int globalY)
{
	// Find the slot under the cursor and move the card there
	const int from = m_cards.indexOf(card);
	int to = from;
	for (int i = 0; i < m_cards.size(); ++i) {
		const QRect r(m_cards[i]->mapToGlobal(QPoint(0, 0)), m_cards[i]->size());
		if (globalY >= r.top() && globalY <= r.bottom()) {
			to = i;
			break;
		}
	}
	if (to == from || from < 0)
		return;
	m_cards.move(from, to);
	m_list->removeWidget(card);
	m_list->insertWidget(to, card);
}

// ============================================================ App & device

namespace
{
	const int VirtualLedColumns = 20;

	QLineEdit * makeLineEdit(QWidget * parent)
	{
		auto * edit = new QLineEdit(parent);
		edit->setObjectName(QStringLiteral("panelEdit"));
		return edit;
	}

	QPushButton * makeButton(const QString & text, QWidget * parent)
	{
		auto * button = new QPushButton(text, parent);
		button->setObjectName(QStringLiteral("panelButton"));
		button->setCursor(Qt::PointingHandCursor);
		return button;
	}

	QLabel * makeWarning(QWidget * parent)
	{
		QLabel * label = makeHint(QString(), parent);
		label->setObjectName(QStringLiteral("warning"));
		label->setVisible(false);
		return label;
	}
}

VirtualLedsView::VirtualLedsView(QWidget * parent) : QWidget(parent)
{
}

void VirtualLedsView::setColors(const QList<QRgb> & colors)
{
	const bool isResized = colors.size() != m_colors.size();
	m_colors = colors;
	if (isResized)
		updateHeight();
	update();
}

void VirtualLedsView::resizeEvent(QResizeEvent *)
{
	updateHeight();
}

void VirtualLedsView::updateHeight()
{
	const int rows = (int(m_colors.size()) + VirtualLedColumns - 1) / VirtualLedColumns;
	setFixedHeight(qCeil(rows * qreal(width()) / VirtualLedColumns));
}

void VirtualLedsView::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	p.setPen(Qt::NoPen);
	const qreal cell = qreal(width()) / VirtualLedColumns;
	for (int i = 0; i < m_colors.size(); ++i) {
		p.setBrush(QColor(m_colors[i]));
		p.drawRoundedRect(QRectF((i % VirtualLedColumns) * cell + 1, (i / VirtualLedColumns) * cell + 1, cell - 2, cell - 2), 2, 2);
	}
}

void AppPage::setVirtualLedColors(const QList<QRgb> & colors)
{
	m_virtualLeds->setColors(colors);
}

AppPage::AppPage(PanelController * controller, QWidget * parent)
	: ModeBody(parent), m_controller(controller)
{
	QVBoxLayout * layout = contentLayout();
	layout->setContentsMargins(ContentSideMargin, 30, ContentSideMargin - 6, 24);

	// --- Device
	addSection(layout, tr("Device"), true);
	auto * deviceRow = new QHBoxLayout();
	m_deviceName = new QLabel(this);
	m_deviceStatus = new QLabel(this);
	m_deviceStatus->setObjectName(QStringLiteral("hint"));
	deviceRow->addWidget(m_deviceName);
	deviceRow->addStretch(1);
	deviceRow->addWidget(m_deviceStatus);
	layout->addLayout(deviceRow);
	m_fps = new QLabel(this);
	m_fps->setObjectName(QStringLiteral("hint"));
	addRow(layout, tr("Frame rate"), m_fps);
	m_fpsWarning = makeWarning(this);
	layout->addWidget(m_fpsWarning);
	m_controlledBy = new QLabel(this);
	m_controlledBy->setObjectName(QStringLiteral("hint"));
	addRow(layout, tr("Controlled by"), m_controlledBy);
	m_virtualLeds = new VirtualLedsView(this);
	layout->addWidget(m_virtualLeds);
	auto * wizard = makeButton(tr("Run setup wizard"), this);
	layout->addWidget(wizard, 0, Qt::AlignLeft);
	layout->addWidget(makeHint(tr("Choose the device, its port, and where each LED sits. Prismatik restarts into the wizard."), this));

	// --- Profiles
	addSection(layout, tr("Profiles"));
	layout->addWidget(new QLabel(tr("Name of this profile"), this));
	m_profileName = makeLineEdit(this);
	layout->addWidget(m_profileName);
	auto * profileButtons = new QHBoxLayout();
	profileButtons->setSpacing(8);
	auto * newProfile = makeButton(tr("New"), this);
	auto * resetProfile = makeButton(tr("Reset"), this);
	resetProfile->setToolTip(tr("Put every setting of this profile back to its default"));
	m_deleteProfile = makeButton(tr("Delete"), this);
	profileButtons->addWidget(newProfile);
	profileButtons->addWidget(resetProfile);
	profileButtons->addWidget(m_deleteProfile);
	profileButtons->addStretch(1);
	layout->addLayout(profileButtons);
	auto * openProfile = new LinkButton(tr("Open the profile file"), this);
	openProfile->setFixedSize(openProfile->sizeHint());
	layout->addWidget(openProfile, 0, Qt::AlignLeft);
	layout->addWidget(makeHint(tr("Each profile keeps its own mode and settings. Switch profiles from the title bar."), this));

	// --- Remote control (API server)
	addSection(layout, tr("Remote control"));
	m_api = new ToggleSwitch(tr("Let apps and plugins control the LEDs"), this);
	layout->addWidget(m_api);
	m_apiLocalOnly = new ToggleSwitch(tr("Only from this computer"), this);
	layout->addWidget(indented(m_apiLocalOnly));
	m_apiPort = makeLineEdit(this);
	m_apiPort->setValidator(new QIntValidator(1, 65535, m_apiPort));
	m_apiPort->setFixedWidth(90);
	addRow(layout, tr("Port"), m_apiPort);
	m_apiError = makeWarning(this);
	layout->addWidget(m_apiError);
	auto * keyRow = new QHBoxLayout();
	keyRow->setSpacing(8);
	keyRow->addWidget(new QLabel(tr("Key"), this));
	m_apiKey = makeLineEdit(this);
	m_apiKey->setPlaceholderText(tr("none"));
	keyRow->addWidget(m_apiKey, 1);
	auto * generate = makeButton(tr("Generate"), this);
	keyRow->addWidget(generate);
	layout->addLayout(keyRow);
	layout->addWidget(makeHint(tr("Apps must send this key to connect. Leave it empty to not ask for one."), this));

	// --- App
	addSection(layout, tr("App"));
	m_language = new DropDown(this);
	QList<DropDown::Item> languages;
	const QStringList names = m_controller->languages();
	for (int i = 0; i < names.size(); ++i)
		languages << DropDown::Item{ names[i], QString(), i };
	m_language->setItems(languages);
	m_language->setFixedWidth(170);
	addRow(layout, tr("Language"), m_language);
	m_theme = new DropDown(this);
	m_theme->setItems({
		{ tr("Dark"), QString(), SettingsScope::Main::Theme::Dark },
		{ tr("Light"), QString(), SettingsScope::Main::Theme::Light },
		{ tr("Same as Windows"), QString(), SettingsScope::Main::Theme::System },
	});
	m_theme->setFixedWidth(170);
	addRow(layout, tr("Theme"), m_theme);
	m_checkUpdates = new ToggleSwitch(tr("Check for updates at startup"), this);
	layout->addWidget(m_checkUpdates);
	m_installUpdates = new ToggleSwitch(tr("Install them automatically"), this);
	layout->addWidget(indented(m_installUpdates));
	m_logging = new DropDown(this);
	m_logging->setItems({
		{ tr("Off"), QString(), int(Debug::ZeroLevel) },
		{ tr("Basic"), QString(), int(Debug::LowLevel) },
		{ tr("Detailed"), QString(), int(Debug::MidLevel) },
		{ tr("Everything"), QString(), int(Debug::HighLevel) },
	});
	m_logging->setFixedWidth(170);
	addRow(layout, tr("Logs"), m_logging);
	auto * openLogs = new LinkButton(tr("Open logs folder"), this);
	openLogs->setFixedSize(openLogs->sizeHint());
	layout->addWidget(openLogs, 0, Qt::AlignLeft);
	layout->addWidget(makeHint(tr("A new log level applies after restarting Prismatik."), this));

	// --- About
	addSection(layout, tr("About"));
	auto * about = new QLabel(tr("Prismatik %1, unofficial build by psieg and contributors. Free software under the GPL v3.")
							  .arg(QStringLiteral(VERSION_STR)), this);
	about->setWordWrap(true);
	layout->addWidget(about);
	auto * aboutLinks = new QHBoxLayout();
	aboutLinks->setSpacing(6);
	auto * credits = new LinkButton(tr("License and credits"), this);
	credits->setFixedSize(credits->sizeHint());
	auto * creditsDot = new QLabel(QStringLiteral("·"), this);
	creditsDot->setObjectName(QStringLiteral("hint"));
	auto * project = new LinkButton(tr("Project page"), this);
	project->setFixedSize(project->sizeHint());
	aboutLinks->addWidget(credits);
	aboutLinks->addWidget(creditsDot);
	aboutLinks->addWidget(project);
	aboutLinks->addStretch(1);
	layout->addLayout(aboutLinks);
	layout->addStretch(1);

	// --- Wiring
	connect(wizard, &QPushButton::clicked, this, [this]() { m_controller->runSetupWizard(); });
	connect(m_profileName, &QLineEdit::editingFinished, this, [this]() {
		const QString name = m_profileName->text().trimmed();
		if (name.isEmpty() || name == Settings::getCurrentProfileName() || !m_controller->renameCurrentProfile(name))
			m_profileName->setText(Settings::getCurrentProfileName());
	});
	connect(newProfile, &QPushButton::clicked, this, [this]() {
		m_controller->createProfile();
		updateFromSettings();
		m_profileName->setFocus();
		m_profileName->selectAll();
	});
	connect(resetProfile, &QPushButton::clicked, this, [this]() {
		if (confirm(tr("Put every setting of the profile \"%1\" back to its default?").arg(Settings::getCurrentProfileName()), tr("Reset"))) {
			m_controller->resetCurrentProfile();
			updateFromSettings();
		}
	});
	connect(m_deleteProfile, &QPushButton::clicked, this, [this]() {
		if (confirm(tr("Delete the profile \"%1\"? This cannot be undone.").arg(Settings::getCurrentProfileName()), tr("Delete"))) {
			m_controller->deleteCurrentProfile();
			updateFromSettings();
		}
	});
	connect(openProfile, &LinkButton::clicked, this, [this]() { m_controller->openCurrentProfileFile(); });

	connect(m_api, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setIsApiEnabled(on);
		m_apiLocalOnly->setEnabled(on);
	});
	connect(m_apiLocalOnly, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setListenOnlyOnLoInterface(on);
	});
	connect(m_apiPort, &QLineEdit::editingFinished, this, [this]() {
		bool ok = false;
		const int port = m_apiPort->text().toInt(&ok);
		if (ok && port != Settings::getApiPort())
			Settings::setApiPort(port);
		m_apiPort->setText(QString::number(Settings::getApiPort()));
	});
	connect(m_apiKey, &QLineEdit::editingFinished, this, [this]() {
		if (m_apiKey->text() != Settings::getApiAuthKey())
			Settings::setApiKey(m_apiKey->text());
	});
	connect(generate, &QPushButton::clicked, this, [this]() {
		const QString key = QUuid::createUuid().toString();
		m_apiKey->setText(key);
		Settings::setApiKey(key);
	});

	connect(m_language, &DropDown::activated, this, [this](const QVariant & index) {
		m_controller->setLanguage(index.toInt());
	});
	connect(m_theme, &DropDown::activated, this, [](const QVariant & theme) {
		Settings::setTheme(theme.toString());
	});
	connect(m_checkUpdates, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setCheckForUpdatesEnabled(on);
		m_installUpdates->setEnabled(on);
	});
	connect(m_installUpdates, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setInstallUpdatesEnabled(on);
	});
	connect(m_logging, &DropDown::activated, this, [this](const QVariant & level) {
		m_controller->setLoggingLevel(level.toInt());
	});
	connect(openLogs, &LinkButton::clicked, this, [this]() { m_controller->openLogsFolder(); });
	connect(credits, &LinkButton::clicked, this, [this]() {
		AboutDialog(m_controller->deviceFirmware()).exec();
		window()->raise();
		window()->activateWindow();
	});
	connect(project, &LinkButton::clicked, this, []() {
		QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/psieg/Lightpack")));
	});

	updateFromSettings();
}

bool AppPage::confirm(const QString & question, const QString & action)
{
	QMessageBox box;
	box.setWindowTitle(QStringLiteral("Prismatik"));
	box.setText(question);
	box.setIcon(QMessageBox::NoIcon);
	box.setWindowFlag(Qt::WindowStaysOnTopHint);
	QPushButton * yes = box.addButton(action, QMessageBox::DestructiveRole);
	box.addButton(tr("Cancel"), QMessageBox::RejectRole);
	box.setStyleSheet(PanelTheme::themed(QStringLiteral(
		"QWidget { background: #262626; color: #e4e4e4; font-family: 'Segoe UI'; font-size: 10pt; }"
		"QPushButton { background: #333333; border: 1px solid #444444; border-radius: 6px; padding: 5px 16px; }"
		"QPushButton:hover { background: #3c3c3c; }")));
	box.exec();
	window()->raise();
	window()->activateWindow();
	return box.clickedButton() == yes;
}

void AppPage::updateFromSettings()
{
	m_updating = true;
	m_deviceName->setText(tr("%1 · %n LEDs", nullptr, Settings::getNumberOfLeds(Settings::getConnectedDevice()))
						  .arg(Settings::getConnectedDeviceName()));
	m_virtualLeds->setVisible(Settings::getConnectedDevice() == SupportedDevices::DeviceTypeVirtual);
	m_profileName->setText(Settings::getCurrentProfileName());
	m_deleteProfile->setEnabled(Settings::findAllProfiles().size() > 1);
	m_api->setChecked(Settings::isApiEnabled());
	m_apiLocalOnly->setChecked(Settings::isListenOnlyOnLoInterface());
	m_apiLocalOnly->setEnabled(m_api->isChecked());
	m_apiPort->setText(QString::number(Settings::getApiPort()));
	m_apiKey->setText(Settings::getApiAuthKey());
	m_language->setCurrentData(m_controller->currentLanguage());
	m_theme->setCurrentData(Settings::getTheme());
	m_checkUpdates->setChecked(Settings::isCheckForUpdatesEnabled());
	m_installUpdates->setChecked(Settings::isInstallUpdatesEnabled());
	m_installUpdates->setEnabled(m_checkUpdates->isChecked());
	m_logging->setCurrentData(Settings::getDebugLevel());
	m_updating = false;
	updateStatus();
}

void AppPage::updateStatus()
{
	m_deviceStatus->setText(m_controller->isDeviceResponding() ? tr("Connected") : tr("Not responding"));

	const bool lightsOn = m_controller->isBacklightOn();
	const DeviceLocked::DeviceLockStatus lock = m_controller->lockStatus();

	// Frame rate of the current mode; unknown while something else sends the colors
	const double fps = m_controller->ledFps();
	const bool showFps = lightsOn && lock == DeviceLocked::Unlocked && fps > 0;
	if (!lightsOn)
		m_fps->setText(tr("Lights off"));
	else if (!showFps)
		m_fps->setText(QStringLiteral("–"));
	else if (Settings::getLightpackMode() == Lightpack::AmbilightMode)
		m_fps->setText(tr("%1 FPS (limit %2)").arg(qRound(fps)).arg(qRound(1000.0 / qMax(1, Settings::getGrabSlowdown()))));
	else
		m_fps->setText(tr("%1 FPS").arg(qRound(fps)));
	m_fpsWarning->setText(tr("This is more than the device's serial port can carry, so the LEDs may lag or flicker. "
							 "Lower the responsiveness, or raise the baud rate in the setup wizard."));
	m_fpsWarning->setVisible(showFps && m_controller->isLedFpsTooHigh());

	switch (lock) {
	case DeviceLocked::Unlocked:
		m_controlledBy->setText(QStringLiteral("Prismatik"));
		break;
	case DeviceLocked::Plugin:
		m_controlledBy->setText(m_controller->lockingPlugin().isEmpty()
			? tr("A plugin") : tr("%1 (plugin)").arg(m_controller->lockingPlugin()));
		break;
	case DeviceLocked::Api:
		m_controlledBy->setText(tr("Another app"));
		break;
	case DeviceLocked::ApiPersist:
		m_controlledBy->setText(tr("Colors left by another app"));
		break;
	}

	const QString error = m_controller->apiError();
	const bool hasError = !error.isEmpty() && Settings::isApiEnabled();
	m_apiError->setText(tr("Remote control could not start on port %1. Another program may be using it: choose another port, "
						   "or close that program and switch remote control off and on.").arg(Settings::getApiPort()));
	m_apiError->setToolTip(error);
	m_apiError->setVisible(hasError);
	if (m_apiPort->property("error").toBool() != hasError) {
		m_apiPort->setProperty("error", hasError);
		m_apiPort->style()->unpolish(m_apiPort);
		m_apiPort->style()->polish(m_apiPort);
	}
}

}
