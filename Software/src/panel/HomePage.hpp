/*
 * HomePage.hpp
 *
 * Home tab: the mode selector at the top, and below it a body that changes
 * with the selected mode.
 */

#pragma once

#include <QList>
#include <QWidget>

#include "enums.hpp"
#include "PanelTheme.hpp"

class QStackedWidget;

namespace Panel
{
class PillButton;
class RoundButton;

class HomePage : public QWidget
{
	Q_OBJECT
public:
	explicit HomePage(QWidget * parent = nullptr);

	// Adds the body shown when mode is selected
	void setModeBody(Lightpack::Mode mode, QWidget * body);

signals:
	void saveAsNewProfileRequested();

public slots:
	void updateFromSettings();

private:
	struct ModeEntry {
		Lightpack::Mode mode;
		PanelTheme::Icon icon;
		QString label;
		QWidget * body;
	};

	void showModeMenu();
	void showProfileMenu();
	void showMode(Lightpack::Mode mode);
	const ModeEntry * entry(Lightpack::Mode mode) const;

	QList<ModeEntry> m_modes;
	PillButton * m_modeButton;
	RoundButton * m_profileButton;
	QStackedWidget * m_bodies;
};

}
