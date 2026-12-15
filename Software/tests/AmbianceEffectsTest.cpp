/*
 * AmbianceEffectsTest.cpp
 */

#include "AmbianceEffectsTest.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include <cmath>

#include "ambiance/AmbianceEffects.hpp"

using namespace Ambiance;

namespace
{
QJsonObject loadJson(const QString & path)
{
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return {};
	return QJsonDocument::fromJson(file.readAll()).object();
}
}

void AmbianceEffectsTest::matchesPythonReference()
{
	const QJsonObject golden = loadJson(QStringLiteral(SRCDIR "ambiance/golden.json"));
	const QJsonArray presets = golden.value(QStringLiteral("presets")).toArray();
	const QJsonArray cases = golden.value(QStringLiteral("cases")).toArray();
	QVERIFY2(!cases.isEmpty(), "golden.json missing or empty: run tests/ambiance/make_golden.py");

	// Far below one step of an 8-bit LED value (1/255 = 0.0039)
	constexpr double Tolerance = 1e-6;
	double worst = 0.0;
	QString worstWhere;
	int values = 0;

	for (const QJsonValue & value : cases) {
		const QJsonObject c = value.toObject();
		Preset preset;
		QString error;
		const QJsonObject presetJson = presets.at(c.value(QStringLiteral("preset")).toInt()).toObject();
		QVERIFY2(Preset::fromJson(presetJson, preset, &error), qPrintable(error));

		const int n = c.value(QStringLiteral("n")).toInt();
		const double t = c.value(QStringLiteral("t")).toDouble();
		const QVector<Rgb> frame = render(n, t, preset);
		QCOMPARE(frame.size(), n);

		const QJsonArray leds = c.value(QStringLiteral("leds")).toArray();
		const QJsonArray rgb = c.value(QStringLiteral("rgb")).toArray();
		for (int k = 0; k < leds.size(); ++k) {
			const Rgb & got = frame[leds[k].toInt()];
			const QJsonArray expected = rgb[k].toArray();
			const double gotValues[3] = { got.r, got.g, got.b };
			for (int ch = 0; ch < 3; ++ch) {
				const double diff = std::fabs(gotValues[ch] - expected[ch].toDouble());
				++values;
				if (diff > worst) {
					worst = diff;
					worstWhere = QStringLiteral("%1, n=%2, t=%3, led %4, channel %5")
						.arg(preset.name).arg(n).arg(t).arg(leds[k].toInt()).arg(ch);
				}
			}
		}
	}
	qInfo("compared %d values, largest difference %.3g (%s)", values, worst, qPrintable(worstWhere));
	QVERIFY2(worst < Tolerance, qPrintable(QStringLiteral("difference %1 at %2").arg(worst).arg(worstWhere)));
}

void AmbianceEffectsTest::seedPresetsAreValid()
{
	const QJsonObject seed = loadJson(QStringLiteral(SRCDIR "../res/ambiances/presets.json"));
	const QJsonArray presets = seed.value(QStringLiteral("presets")).toArray();
	QVERIFY(presets.size() >= 25);
	const QStringList effects = effectNames();
	for (const QJsonValue & value : presets) {
		Preset preset;
		QString error;
		QVERIFY2(Preset::fromJson(value.toObject(), preset, &error), qPrintable(error));
		QVERIFY2(effects.contains(preset.effect), qPrintable(preset.name));
	}
}

void AmbianceEffectsTest::parsesHexColors()
{
	Rgb c;
	QVERIFY(parseHexColor(QStringLiteral("#FF8000"), c));
	QCOMPARE(c.r, 1.0);
	QCOMPARE(c.g, 128 / 255.0);
	QCOMPARE(c.b, 0.0);
	QVERIFY(parseHexColor(QStringLiteral(" abc "), c));
	QCOMPARE(c.r, 0xAA / 255.0);
	QVERIFY(!parseHexColor(QStringLiteral("#12"), c));
	QVERIFY(!parseHexColor(QStringLiteral("#GG0000"), c));
}

void AmbianceEffectsTest::rejectsBadPresets()
{
	Preset preset;
	QString error;
	QVERIFY(!Preset::fromJson(QJsonObject{ { QStringLiteral("effect"), QStringLiteral("aurora") } }, preset, &error));
	QVERIFY(!Preset::fromJson(QJsonObject{ { QStringLiteral("name"), QStringLiteral("x") },
										   { QStringLiteral("palette"), QJsonArray{ QStringLiteral("nope") } } }, preset, &error));
	QVERIFY(error.contains(QStringLiteral("nope")));
	QVERIFY(!Preset::fromJson(QJsonObject{ { QStringLiteral("name"), QStringLiteral("x") } }, preset, &error));
}
