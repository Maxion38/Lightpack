/*
 * AmbianceBody.hpp
 *
 * Home page body for the Ambiance mode: the presets as animated cards (like
 * the plugin's panel), their intensity and the playlist.
 */

#pragma once

#include <QAbstractButton>
#include <QElapsedTimer>
#include <QTimer>
#include <QVector>

#include "ModeBodies.hpp"
#include "ambiance/AmbianceEffects.hpp"

class QGridLayout;

namespace Panel
{

// One preset: a strip showing its animation, its name and its tags
class AmbianceCard : public QAbstractButton
{
	Q_OBJECT
public:
	AmbianceCard(const Ambiance::Preset & preset, QWidget * parent = nullptr);
	const Ambiance::Preset & preset() const { return m_preset; }
	void setPreview(const QVector<QColor> & colors);
	QSize sizeHint() const override;
protected:
	void paintEvent(QPaintEvent * event) override;
	void enterEvent(QEnterEvent * event) override;
	void leaveEvent(QEvent * event) override;
private:
	Ambiance::Preset m_preset;
	QVector<QColor> m_preview;
	bool m_hovered = false;
};

class AmbianceBody : public ModeBody
{
	Q_OBJECT
public:
	explicit AmbianceBody(QWidget * parent = nullptr);
public slots:
	void updateFromSettings() override;
protected:
	void showEvent(QShowEvent * event) override;
	void hideEvent(QHideEvent * event) override;
private:
	void rebuildCards();
	void animate();

	SliderRow * m_intensity;
	QGridLayout * m_grid;
	QList<AmbianceCard *> m_cards;
	ToggleSwitch * m_playlist;
	DropDown * m_playlistMinutes;
	QLabel * m_playlistHint;
	QLabel * m_fileError;
	QTimer m_animation;
	QElapsedTimer m_clock;
};

}
