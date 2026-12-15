/*
 * HomePage.cpp
 */

#include "HomePage.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "PanelWidgets.hpp"
#include "Settings.hpp"

using namespace SettingsScope;

namespace Panel
{

HomePage::HomePage(QWidget * parent)
	: QWidget(parent)
{
	m_modes = {
		{ Lightpack::AmbilightMode, PanelTheme::Icon::Monitor, tr("Ambilight"), nullptr },
		{ Lightpack::MoodLampMode, PanelTheme::Icon::Lamp, tr("Mood lamp"), nullptr },
		{ Lightpack::AmbianceMode, PanelTheme::Icon::Sparkle, tr("Ambiance"), nullptr },
#ifdef SOUNDVIZ_SUPPORT
		{ Lightpack::SoundVisualizeMode, PanelTheme::Icon::SoundWave, tr("Sound visualization"), nullptr },
#endif
	};

	auto * layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 30, 0, 0);
	layout->setSpacing(0);

	m_modeButton = new PillButton(this);
	m_modeButton->setFixedSize(m_modeButton->sizeHint());
	m_modeButton->setToolTip(tr("What the LEDs show"));
	m_profileButton = new RoundButton(PanelTheme::Icon::Save, this);
	m_profileButton->setFixedSize(m_profileButton->sizeHint());
	m_profileButton->setToolTip(tr("Save this setup in a profile"));
	auto * top = new QHBoxLayout();
	top->setSpacing(10);
	top->addStretch(1);
	top->addWidget(m_modeButton);
	top->addWidget(m_profileButton);
	top->addStretch(1);
	layout->addLayout(top);
	layout->addSpacing(24);

	m_bodies = new QStackedWidget(this);
	layout->addWidget(m_bodies, 1);

	// Every mode starts with an empty body; the real ones are added by setModeBody()
	for (ModeEntry & mode : m_modes) {
		mode.body = new QWidget(m_bodies);
		m_bodies->addWidget(mode.body);
	}

	connect(m_modeButton, &PillButton::clicked, this, &HomePage::showModeMenu);
	connect(m_profileButton, &RoundButton::clicked, this, &HomePage::showProfileMenu);
	connect(Settings::settingsSingleton(), &Settings::lightpackModeChanged, this, &HomePage::showMode);

	updateFromSettings();
}

void HomePage::setModeBody(Lightpack::Mode mode, QWidget * body)
{
	for (ModeEntry & entry : m_modes) {
		if (entry.mode != mode)
			continue;
		const int index = m_bodies->indexOf(entry.body);
		m_bodies->removeWidget(entry.body);
		entry.body->deleteLater();
		entry.body = body;
		m_bodies->insertWidget(index, body);
	}
	updateFromSettings();
}

void HomePage::updateFromSettings()
{
	showMode(Settings::getLightpackMode());
}

const HomePage::ModeEntry * HomePage::entry(Lightpack::Mode mode) const
{
	for (const ModeEntry & e : m_modes)
		if (e.mode == mode)
			return &e;
	return m_modes.isEmpty() ? nullptr : &m_modes.first();
}

void HomePage::showMode(Lightpack::Mode mode)
{
	const ModeEntry * e = entry(mode);
	if (!e)
		return;
	m_modeButton->setText(e->label);
	m_modeButton->setIconKind(e->icon);
	m_bodies->setCurrentWidget(e->body);
}

void HomePage::showProfileMenu()
{
	QMenu menu(this);
	PanelTheme::roundMenu(&menu);
	menu.setObjectName(QStringLiteral("panelMenu"));
	QAction * saveAsNew = menu.addAction(PanelTheme::makeIcon(PanelTheme::Icon::Plus, 18, PanelTheme::icon(), PanelTheme::iconActive()),
										 tr("Save as a new profile..."));
	const bool isModified = Settings::isCurrentProfileModified();
	const QString name = fontMetrics().elidedText(Settings::getCurrentProfileName(), Qt::ElideRight, 160)
		.replace(QLatin1Char('&'), QLatin1String("&&"));
	QAction * update = menu.addAction(PanelTheme::makeIcon(PanelTheme::Icon::Layers, 18, PanelTheme::icon(), PanelTheme::iconActive()),
									  isModified ? tr("Update \"%1\"").arg(name) : tr("\"%1\" is up to date").arg(name));
	update->setEnabled(isModified);
	// Right-aligned under the button
	const QPoint corner = m_profileButton->mapToGlobal(QPoint(m_profileButton->width(), m_profileButton->height() + 4));
	QAction * chosen = menu.exec(corner - QPoint(menu.sizeHint().width(), 0));
	if (chosen == saveAsNew)
		emit saveAsNewProfileRequested();
	else if (chosen && chosen == update)
		Settings::keepCurrentProfileChanges();
}

void HomePage::showModeMenu()
{
	QMenu menu(this);
	PanelTheme::roundMenu(&menu);
	menu.setObjectName(QStringLiteral("panelMenu"));
	const Lightpack::Mode current = Settings::getLightpackMode();
	for (const ModeEntry & e : m_modes) {
		QAction * action = menu.addAction(PanelTheme::makeIcon(e.icon, 18, PanelTheme::icon(), PanelTheme::iconActive()), e.label);
		action->setCheckable(true);
		action->setChecked(e.mode == current);
		action->setData(static_cast<int>(e.mode));
	}
	menu.setMinimumWidth(m_modeButton->width());
	QAction * chosen = menu.exec(m_modeButton->mapToGlobal(QPoint(0, m_modeButton->height() + 4)));
	if (!chosen)
		return;
	const auto mode = static_cast<Lightpack::Mode>(chosen->data().toInt());
	if (mode != current)
		Settings::setLightpackMode(mode);
}

}
