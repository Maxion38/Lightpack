/*
 * AmbianceManager.hpp
 *
 * Plays the ambiance presets on the LEDs (the "Ambiance" mode), like the
 * Ambiances plugin did: 30 frames per second, a short crossfade when the
 * preset changes, and a playlist that moves to the next preset on its own.
 */

#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QRgb>
#include <QTimer>

#include "AmbianceEffects.hpp"

class AmbianceManager : public QObject
{
	Q_OBJECT
public:
	explicit AmbianceManager(QObject * parent = nullptr);

	void start(bool isEnabled);
	void reset();

	// Converts a rendered frame to LED colors the way the plugin did
	static QList<QRgb> toColors(const QVector<Ambiance::Rgb> & frame, double gain);

signals:
	void updateLedsColors(const QList<QRgb> & colors);
	void frametime(double frameMs); // average over a second; 0 = no frame was sent

public slots:
	void initFromSettings();
	void settingsProfileChanged(const QString & profileName);
	void setPreset(const QString & name);
	void setIntensity(int value);
	void setPlaylistEnabled(bool isEnabled);
	void setPlaylistMinutes(int minutes);
	void setNumberOfLeds(int value);
	void setSendDataOnlyIfColorsChanged(bool state);

private slots:
	void onPresetsChanged();
	void updateColors();

private:
	void switchTo(int index, double fadeSeconds);
	void nextInPlaylist();

	bool m_isEnabled = false;
	int m_numberOfLeds = 0;
	int m_intensity = 70;
	bool m_isPlaylistEnabled = false;
	int m_playlistMinutes = 15;
	bool m_isSendDataOnlyIfColorsChanged = false;

	// Current preset, and the one fading out (kept by value: the library may reload)
	Ambiance::Preset m_current;
	bool m_hasCurrent = false;
	Ambiance::Preset m_previous;
	bool m_isFading = false;
	double m_fadeStart = 0.0;
	double m_fadeSeconds = 0.0;

	QTimer m_timer;
	QElapsedTimer m_clock;          // animation time
	QElapsedTimer m_sincePlaylistStep;
	QList<QRgb> m_lastColors;

	void countFrame(bool sent);
	QElapsedTimer m_sinceFrametime;
	int m_framesSent = 0;
};
