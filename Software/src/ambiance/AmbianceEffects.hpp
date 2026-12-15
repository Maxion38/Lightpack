/*
 * AmbianceEffects.hpp
 *
 * Animated light effects for the Ambiance mode, ported line by line from the
 * Python reference (tests/ambiance/effects_reference.py). The output must stay
 * identical to it: AmbianceEffectsTest compares both on golden data.
 *
 * LEDs are assumed to go around the screen: position p = i / n is cyclic.
 * Colors are doubles in 0..1.
 */

#pragma once

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

namespace Ambiance
{

struct Rgb {
	double r = 0.0;
	double g = 0.0;
	double b = 0.0;
};

struct Preset {
	QString name;
	QStringList tags;
	QString effect;                 // static, gradient, breathe, aurora, ocean, candle, twinkle, orbit, rainbow, lava
	QVector<Rgb> palette;
	QHash<QString, double> params;  // speed, scale, brightness, floor, period, depth, density, saturation...

	double param(const QString & key, double defaultValue) const { return params.value(key, defaultValue); }

	// Reads one entry of presets.json. Returns false (with a reason) if it is unusable.
	static bool fromJson(const QJsonObject & json, Preset & preset, QString * error = nullptr);
};

// "#RRGGBB" or "#RGB"
bool parseHexColor(const QString & hex, Rgb & out);

// Names of the effects, in the order of the Python EFFECTS table
QStringList effectNames();

// Renders n LEDs at time t (seconds), including the preset's relative brightness.
// Unknown effects fall back to "gradient", like the Python version.
QVector<Rgb> render(int n, double t, const Preset & preset);

// Perceptual (squared) mix, also used for crossfades
Rgb mix(const Rgb & c1, const Rgb & c2, double k);

}
