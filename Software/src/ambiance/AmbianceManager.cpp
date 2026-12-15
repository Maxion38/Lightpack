/*
 * AmbianceManager.cpp
 */

#include "AmbianceManager.hpp"

#include "AmbianceLibrary.hpp"
#include "Settings.hpp"
#include "debug.h"

using namespace SettingsScope;

namespace
{
	// Same values as the plugin's config.json
	constexpr int FramesPerSecond = 30;
	constexpr double CrossfadeSeconds = 1.5;
	constexpr double PlaylistCrossfadeSeconds = 6.0;
}

AmbianceManager::AmbianceManager(QObject * parent)
	: QObject(parent)
{
	m_timer.setTimerType(Qt::PreciseTimer);
	m_timer.setInterval(1000 / FramesPerSecond);
	connect(&m_timer, &QTimer::timeout, this, &AmbianceManager::updateColors);
	connect(Ambiance::Library::instance(), &Ambiance::Library::presetsChanged, this, &AmbianceManager::onPresetsChanged);
	m_clock.start();
	m_sincePlaylistStep.start();
	initFromSettings();
}

void AmbianceManager::start(bool isEnabled)
{
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << isEnabled;
	m_isEnabled = isEnabled;
	if (m_isEnabled) {
		m_lastColors.clear(); // send the first frame even if nothing changed
		m_sincePlaylistStep.restart();
		m_sinceFrametime.start();
		m_framesSent = 0;
		updateColors();
		m_timer.start();
	} else {
		m_timer.stop();
		m_isFading = false;
	}
}

void AmbianceManager::reset()
{
	m_lastColors.clear();
}

void AmbianceManager::initFromSettings()
{
	m_numberOfLeds = Settings::getNumberOfLeds(Settings::getConnectedDevice());
	m_intensity = Settings::getAmbianceIntensity();
	m_isPlaylistEnabled = Settings::isAmbiancePlaylistEnabled();
	m_playlistMinutes = Settings::getAmbiancePlaylistMinutes();
	m_isSendDataOnlyIfColorsChanged = Settings::isSendDataOnlyIfColorsChanges();
	m_hasCurrent = false;
	setPreset(Settings::getAmbiancePreset());
}

void AmbianceManager::settingsProfileChanged(const QString & profileName)
{
	Q_UNUSED(profileName);
	initFromSettings();
}

void AmbianceManager::setPreset(const QString & name)
{
	const Ambiance::Library * library = Ambiance::Library::instance();
	if (library->presets().isEmpty())
		return;
	if (m_hasCurrent && m_current.name == name)
		return;
	int index = library->indexOf(name);
	if (index < 0)
		index = 0; // unknown name: first preset, like the plugin
	switchTo(index, CrossfadeSeconds);
}

void AmbianceManager::switchTo(int index, double fadeSeconds)
{
	const Ambiance::Preset & next = Ambiance::Library::instance()->presets().at(index);
	// Fade only while playing; a mode or profile change starts directly
	if (m_hasCurrent && m_isEnabled && fadeSeconds > 0) {
		m_previous = m_current;
		m_isFading = true;
		m_fadeStart = m_clock.elapsed() / 1000.0;
		m_fadeSeconds = fadeSeconds;
	}
	m_current = next;
	m_hasCurrent = true;
	m_sincePlaylistStep.restart();
	DEBUG_LOW_LEVEL << Q_FUNC_INFO << m_current.name;
}

void AmbianceManager::onPresetsChanged()
{
	// Keep the current preset (by name) with its new values, if it is still there
	const Ambiance::Library * library = Ambiance::Library::instance();
	if (library->presets().isEmpty())
		return;
	const int index = library->indexOf(m_hasCurrent ? m_current.name : Settings::getAmbiancePreset());
	m_current = library->presets().at(qMax(0, index));
	m_hasCurrent = true;
}

void AmbianceManager::setIntensity(int value)
{
	m_intensity = value;
}

void AmbianceManager::setPlaylistEnabled(bool isEnabled)
{
	m_isPlaylistEnabled = isEnabled;
	m_sincePlaylistStep.restart();
}

void AmbianceManager::setPlaylistMinutes(int minutes)
{
	m_playlistMinutes = minutes;
}

void AmbianceManager::setNumberOfLeds(int value)
{
	m_numberOfLeds = value;
	m_lastColors.clear();
}

void AmbianceManager::setSendDataOnlyIfColorsChanged(bool state)
{
	m_isSendDataOnlyIfColorsChanged = state;
}

void AmbianceManager::nextInPlaylist()
{
	const Ambiance::Library * library = Ambiance::Library::instance();
	const QList<int> playlist = library->playlist();
	if (playlist.isEmpty())
		return;
	const int position = playlist.indexOf(library->indexOf(m_current.name));
	const int next = position < 0 ? playlist.first() : playlist.at((position + 1) % playlist.size());
	switchTo(next, PlaylistCrossfadeSeconds);
	// Saved like a choice made by hand; setPreset() sees it is already current
	Settings::setAmbiancePreset(m_current.name);
}

QList<QRgb> AmbianceManager::toColors(const QVector<Ambiance::Rgb> & frame, double gain)
{
	// prismalib.to_255 with gamma 1.0: clamp(v * gain) * 255, rounded half up
	auto channel = [gain](double v) {
		return int(qBound(0.0, v * gain, 1.0) * 255 + 0.5);
	};
	QList<QRgb> colors;
	colors.reserve(frame.size());
	for (const Ambiance::Rgb & c : frame)
		colors << qRgb(channel(c.r), channel(c.g), channel(c.b));
	return colors;
}

void AmbianceManager::updateColors()
{
	if (!m_isEnabled || !m_hasCurrent || m_numberOfLeds <= 0)
		return;

	if (m_isPlaylistEnabled && m_sincePlaylistStep.elapsed() > qint64(m_playlistMinutes) * 60 * 1000)
		nextInPlaylist();

	const double t = m_clock.elapsed() / 1000.0;
	QVector<Ambiance::Rgb> frame = Ambiance::render(m_numberOfLeds, t, m_current);
	if (m_isFading) {
		double k = (t - m_fadeStart) / qMax(m_fadeSeconds, 0.01);
		if (k >= 1.0) {
			m_isFading = false;
		} else {
			k = k * k * (3 - 2 * k);
			const QVector<Ambiance::Rgb> old = Ambiance::render(m_numberOfLeds, t, m_previous);
			for (int i = 0; i < frame.size(); ++i)
				frame[i] = Ambiance::mix(old[i], frame[i], k);
		}
	}

	const QList<QRgb> colors = toColors(frame, m_intensity / 100.0);
	if (m_isSendDataOnlyIfColorsChanged && colors == m_lastColors) {
		countFrame(false);
		return;
	}
	m_lastColors = colors;
	emit updateLedsColors(colors);
	countFrame(true);
}

void AmbianceManager::countFrame(bool sent)
{
	if (sent)
		++m_framesSent;
	if (!m_sinceFrametime.hasExpired(1000))
		return;
	const qint64 elapsed = m_sinceFrametime.restart();
	emit frametime(m_framesSent > 0 ? double(elapsed) / m_framesSent : 0.0);
	m_framesSent = 0;
}
