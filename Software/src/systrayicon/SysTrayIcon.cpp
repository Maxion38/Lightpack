/*
 * SysTrayIcon.cpp
 *
 *	Created on: 11/23/2013
 *		Project: Prismatik 
 *
 *	Copyright (c) 2013 tim
 *
 *	Lightpack is an open-source, USB content-driving ambient lighting
 *	hardware.
 *
 *	Prismatik is a free, open-source software: you can redistribute it and/or 
 *	modify it under the terms of the GNU General Public License as published 
 *	by the Free Software Foundation, either version 2 of the License, or
 *	(at your option) any later version.
 *
 *	Prismatik and Lightpack files is distributed in the hope that it will be
 *	useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
 *	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	See the GNU 
 *	General Public License for more details.
 *
 *	You should have received a copy of the GNU General Public License
 *	along with this program.	If not, see <http://www.gnu.org/licenses/>.
 *
 */
#include "SysTrayIcon.hpp"

#include <QStringList>
#include <QSystemTrayIcon>
#include <QDesktopServices>
#include <QNetworkReply>
#include "Settings.hpp"
#include "panel/PanelTheme.hpp"

SysTrayIcon::SysTrayIcon(QObject *parent) :
	QObject(parent)
{

	QMenu *trayIconMenu = new QMenu();

	createActions();

	fillProfilesFromSettings();

	trayIconMenu->addAction(_switchOnBacklightAction);
	trayIconMenu->addAction(_switchOffBacklightAction);
	trayIconMenu->addMenu(_profilesMenu);
	trayIconMenu->addAction(_openAction);
	trayIconMenu->addSeparator();
	trayIconMenu->addAction(_quitAction);

	_qsystray = new QSystemTrayIcon();
	_qsystray->setContextMenu(trayIconMenu);
	applyTheme();
}

SysTrayIcon::~SysTrayIcon()
{
	delete _qsystray->contextMenu();
	delete _profilesMenu;
	delete _qsystray;
}

void SysTrayIcon::init()
{
	connect(_qsystray, &QSystemTrayIcon::activated, this, &SysTrayIcon::onTrayIcon_Activated);
	connect(_qsystray, &QSystemTrayIcon::messageClicked, this, &SysTrayIcon::onTrayIcon_MessageClicked);

	connect(&_updatesProcessor, &UpdatesProcessor::readyRead, this, &SysTrayIcon::onCheckUpdate_Finished);

	_pixmapCache.insert("lock32", new QPixmap(QPixmap(":/icons/lock.png").scaledToWidth(32, Qt::SmoothTransformation)));
	_pixmapCache.insert("on32", new QPixmap(QPixmap(":/icons/on.png").scaledToWidth(32, Qt::SmoothTransformation)));
	_pixmapCache.insert("off32", new QPixmap(QPixmap(":/icons/off.png").scaledToWidth(32, Qt::SmoothTransformation)));
	_pixmapCache.insert("error32", new QPixmap(QPixmap(":/icons/error.png").scaledToWidth(32, Qt::SmoothTransformation)));
	_pixmapCache.insert("persist32", new QPixmap(QPixmap(":/icons/persist.png").scaledToWidth(32, Qt::SmoothTransformation)));

	setStatus(SysTrayIcon::StatusOn);
	_qsystray->show();
}

bool SysTrayIcon::isVisible() const
{
	return _qsystray->isVisible();
}

void SysTrayIcon::showMessage(const QString &title, const QString &text, QSystemTrayIcon::MessageIcon icon)
{
	_trayMessage = SysTrayIcon::MessageGeneric;
	_qsystray->showMessage(title, text, icon);
}

void SysTrayIcon::showMessage(const Message msg)
{
	switch (msg)
	{
		case SysTrayIcon::MessageAnotherInstance:
			_qsystray->showMessage(tr("Prismatik"), tr("Application already running"));
			break;
		case SysTrayIcon::MessageUpdateFirmware:
			_qsystray->showMessage(tr("Lightpack firmware update"), tr("Click on this message to open lightpack downloads page"));
			break;
		default:
			_trayMessage = SysTrayIcon::MessageGeneric;
			return;
	}
	_trayMessage = msg;
}

void SysTrayIcon::show()
{
	_qsystray->show();
}

void SysTrayIcon::hide()
{
	_qsystray->hide();
}

QString SysTrayIcon::toolTip() const
{
	return _qsystray->toolTip();
}

void SysTrayIcon::retranslateUi()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;
	_switchOnBacklightAction->setText(tr("Turn on"));
	_switchOffBacklightAction->setText(tr("Turn off"));
	_openAction->setText(tr("Open Prismatik"));
	_quitAction->setText(tr("Quit"));
	_profilesMenu->setTitle(tr("Profile"));

	fillProfilesFromSettings();

	switch (_status)
	{
		case SysTrayIcon::StatusOn:
			_qsystray->setToolTip(tr("Enabled profile: %1").arg(SettingsScope::Settings::getCurrentProfileName()));
			break;
		case SysTrayIcon::StatusOff:
			_qsystray->setToolTip(tr("Disabled"));
			break;
		case SysTrayIcon::StatusError:
			_qsystray->setToolTip(tr("Error with connection device, verbose in logs"));
			break;
		default:
			qWarning() << Q_FUNC_INFO << "_status contains crap =" << _status;
			break;
	}
}

void SysTrayIcon::checkUpdate()
{
	_updatesProcessor.requestUpdates();
}

void SysTrayIcon::setStatus(const Status status, const QString *arg)
{
	switch (status)
	{
		case SysTrayIcon::StatusOn:
			setPossibleActions(false, true);
			_qsystray->setIcon(QIcon(*_pixmapCache["on32"]));

			if (SettingsScope::Settings::isProfileLoaded())
				_qsystray->setToolTip(tr("Enabled profile: %1").arg(SettingsScope::Settings::getCurrentProfileName()));
			break;

		case SysTrayIcon::StatusLockedByApi:
			setPossibleActions(false, true);
			_qsystray->setIcon(QIcon(*_pixmapCache["lock32"]));
			_qsystray->setToolTip(tr("Device locked via API"));
			break;
		case SysTrayIcon::StatusLockedByPlugin:
			setPossibleActions(false, true);
			_qsystray->setIcon(QIcon(*_pixmapCache["lock32"]));
			_qsystray->setToolTip(tr("Device locked via Plugin") + " (" + (*arg) + ")");
			break;
		case SysTrayIcon::StatusApiPersist:
			setPossibleActions(true, true);
			_qsystray->setIcon(QIcon(*_pixmapCache["persist32"]));
			_qsystray->setToolTip(tr("API colors persisted"));
			break;

		case SysTrayIcon::StatusOff:
			setPossibleActions(true, false);
			_qsystray->setIcon(QIcon(*_pixmapCache["off32"]));
			_qsystray->setToolTip(tr("Disabled"));
			break;

		case SysTrayIcon::StatusError:
			setPossibleActions(false, true);
			_qsystray->setIcon(QIcon(*_pixmapCache["error32"]));
			_qsystray->setToolTip(tr("Error with connection device, verbose in logs"));
			break;
		default:
			qWarning() << Q_FUNC_INFO << "status = " << status;
			return;
			break;
	}
	_status = status;
}

void SysTrayIcon::updateProfiles()
{
	fillProfilesFromSettings();
	if (_status == SysTrayIcon::StatusOn) {
		QString profileName = SettingsScope::Settings::getCurrentProfileName();
		setStatus(_status, &profileName);
	}
}


void SysTrayIcon::onCheckUpdate_Finished()
{
	using namespace SettingsScope;
	QList<UpdateInfo> updates = _updatesProcessor.readUpdates();
	if (updates.size() > 0) {
		if (updates.size() > 1) {
			_trayMessage = SysTrayIcon::MessageGeneric;
			_trayMsgUrl = QUrl("https://github.com/psieg/Lightpack/releases");
			_qsystray->showMessage("Multiple updates are available", "Click to open the downloads page");
		} else {
			UpdateInfo& update = updates.last();
#ifdef Q_OS_WIN
			if (Settings::isInstallUpdatesEnabled() && !update.pkgUrl.isEmpty() && !update.sigUrl.isEmpty()) {
				_trayMessage = SysTrayIcon::MessageNoAction;
				_trayMsgUrl = QUrl("");
				_qsystray->showMessage("Prismatik Update", "An update is being downloaded and will be applied shortly.");
				_updatesProcessor.loadUpdate(update);
				return;
			}
#endif
			const QUrl candidateUrl(update.url, QUrl::StrictMode);
			if (candidateUrl.isValid() &&
				candidateUrl.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) == 0 &&
				!candidateUrl.host().isEmpty())
			{
				_trayMessage = SysTrayIcon::MessageGeneric;
				_trayMsgUrl = candidateUrl;
			} else {
				_trayMessage = SysTrayIcon::MessageNoAction;
				_trayMsgUrl = QUrl();
			}
			_qsystray->showMessage(update.title, update.text);
		}
	}
}

void SysTrayIcon::onProfileAction_Triggered()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;
	QString profileName = static_cast<QAction*>(sender())->data().toString();
	emit profileSwitched(profileName);
}

void SysTrayIcon::onTrayIcon_MessageClicked()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << _trayMessage;

	switch (_trayMessage)
	{
		case SysTrayIcon::MessageUpdateFirmware:
			if (SettingsScope::Settings::getConnectedDevice() == SupportedDevices::DeviceTypeLightpack)
			{
				// Open lightpack downloads page
				QDesktopServices::openUrl(QUrl("https://github.com/psieg/Lightpack/releases", QUrl::TolerantMode));
			}
			break;
		case SysTrayIcon::MessageGeneric:
			if (_trayMsgUrl.isValid() &&
				_trayMsgUrl.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) == 0 &&
				!_trayMsgUrl.host().isEmpty())
			{
				QDesktopServices::openUrl(_trayMsgUrl);
			}
			break;

		default:
			break;
	}
}

void SysTrayIcon::onTrayIcon_Activated(QSystemTrayIcon::ActivationReason reason)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	switch (reason)
	{
		case QSystemTrayIcon::Trigger:
			emit togglePanel(_qsystray->geometry());
			break;

		case QSystemTrayIcon::DoubleClick:
			switch (_status)
			{
				case SysTrayIcon::StatusOff:
					setStatus(SysTrayIcon::StatusOn);
					emit backlightOn();
					break;
				case SysTrayIcon::StatusOn:
				case SysTrayIcon::StatusLockedByApi:
				case SysTrayIcon::StatusLockedByPlugin:
				case SysTrayIcon::StatusError:
					setStatus(SysTrayIcon::StatusOff);
					emit backlightOff();
					break;
				default:
					qWarning() << Q_FUNC_INFO << "_status = " << _status;
					break;
			}
			break;

		case QSystemTrayIcon::MiddleClick:
			emit toggleSettings();
			break;

			//	#	ifdef Q_OS_WIN
		case QSystemTrayIcon::Context:
			// Hide the tray after losing focus
			//
			// In Linux (Ubuntu 10.04) this code grab keyboard input and
			// not give it back to the text editor after close application with
			// "Quit" button in the tray menu
			_qsystray->contextMenu()->activateWindow();
			break;
			//	#	endif


		default:
			;
	}
}

void SysTrayIcon::createActions()
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO;

	_switchOnBacklightAction = new QAction(tr("Turn on"), this);
	connect(_switchOnBacklightAction, &QAction::triggered, this, &SysTrayIcon::backlightOn);

	_switchOffBacklightAction = new QAction(tr("Turn off"), this);
	connect(_switchOffBacklightAction, &QAction::triggered, this, &SysTrayIcon::backlightOff);

	_profilesMenu = new QMenu(tr("Profile"));

	_openAction = new QAction(tr("Open Prismatik"), this);
	connect(_openAction, &QAction::triggered, this, [this]() { emit openPanel(_qsystray->geometry()); });

	_quitAction = new QAction(tr("Quit"), this);
	connect(_quitAction, &QAction::triggered, this, &SysTrayIcon::quit);
}

void SysTrayIcon::applyTheme()
{
	using namespace PanelTheme;
	styleMenu(_qsystray->contextMenu());
	styleMenu(_profilesMenu);

	auto menuIcon = [](Icon kind, const QColor & color) { return makeIcon(kind, 16, color, color); };
	_switchOnBacklightAction->setIcon(menuIcon(Icon::Sun, sun()));
	_switchOffBacklightAction->setIcon(menuIcon(Icon::Moon, icon()));
	_profilesMenu->setIcon(menuIcon(Icon::Layers, icon()));
	_openAction->setIcon(menuIcon(Icon::Sliders, icon()));
	_quitAction->setIcon(menuIcon(Icon::Close, icon()));
}

void SysTrayIcon::setPossibleActions(bool turnOn, bool turnOff)
{
	_switchOnBacklightAction->setVisible(turnOn);
	_switchOffBacklightAction->setVisible(turnOff);
}

void SysTrayIcon::fillProfilesFromSettings()
{
	using namespace SettingsScope;
	QAction *profileAction;

	_profilesMenu->clear();

	QStringList profiles = Settings::findAllProfiles();

	for (int i = 0; i < profiles.count(); i++) {
		profileAction = new QAction(QString(profiles[i]).replace(QLatin1Char('&'), QLatin1String("&&")), _profilesMenu);
		profileAction->setData(profiles[i]);
		profileAction->setCheckable(true);
		if (SettingsScope::Settings::isProfileLoaded() && profiles[i].compare(Settings::getCurrentProfileName()) == 0) {
			profileAction->setChecked(true);
		}
		_profilesMenu->addAction(profileAction);
		connect(profileAction, &QAction::triggered, this, &SysTrayIcon::onProfileAction_Triggered);
	}
}
