/*
 * AmbianceEffects.cpp
 *
 * Keep each function in step with tests/ambiance/effects_reference.py: same
 * operations in the same order, so results match to the last few bits.
 * Python specifics reproduced here: "%" on floats is a floor modulo, and
 * _hash() works modulo 2^32 on unbounded integers.
 */

#include "AmbianceEffects.hpp"

#include <QJsonArray>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Ambiance
{

namespace
{
constexpr double Tau = 6.283185307179586; // math.pi * 2

// Python's float modulo: the result has the sign of the divisor
double pymod(double a, double b)
{
	double r = std::fmod(a, b);
	if (r != 0.0 && ((r < 0.0) != (b < 0.0)))
		r += b;
	return r;
}

double clamp01(double v)
{
	return std::min(std::max(v, 0.0), 1.0);
}

// ------------------------------------------------------------------ utilities

double hash01(int64_t i)
{
	uint32_t x = static_cast<uint32_t>(static_cast<uint64_t>(i) * 374761393ull + 668265263ull);
	x = (x ^ (x >> 13)) * 1274126177u;
	return ((x ^ (x >> 16)) & 0xFFFFu) / 65535.0;
}

// Smoothed 1D value noise, 0..1
double noise(double x, int seed = 0)
{
	const double xi = std::floor(x);
	double f = x - xi;
	f = f * f * (3 - 2 * f);
	const int64_t base = static_cast<int64_t>(xi);
	const double a = hash01(base + seed * 7919);
	const double b = hash01(base + 1 + seed * 7919);
	return a + (b - a) * f;
}

// Noise that loops around the screen (no seam between the first and last LED)
double cycNoise(double p, double t, double freq, double speed, int seed = 0)
{
	const double a = noise(p * freq + t * speed, seed);
	const double b = noise((p - 1.0) * freq + t * speed, seed);
	return a * (1 - p) + b * p;
}

Rgb scale(const Rgb & c, double k)
{
	return { c.r * k, c.g * k, c.b * k };
}

Rgb palAt(const QVector<Rgb> & pal, double t, bool cyclic = true)
{
	const int n = pal.size();
	if (n == 1)
		return pal[0];
	double x;
	int i;
	int j;
	if (cyclic) {
		t = pymod(t, 1.0);
		x = t * n;
		i = static_cast<int>(x) % n;
		j = (i + 1) % n;
	} else {
		t = std::min(std::max(t, 0.0), 1.0);
		x = t * (n - 1);
		i = std::min(static_cast<int>(x), n - 2);
		j = i + 1;
	}
	double f = clamp01(cyclic ? x - std::floor(x) : x - i);
	f = f * f * (3 - 2 * f);
	return mix(pal[i], pal[j], f);
}

Rgb hsv(double h, double s, double v)
{
	h = pymod(h, 1.0) * 6;
	const int i = static_cast<int>(h);
	const double f = h - i;
	const double p = v * (1 - s);
	const double q = v * (1 - s * f);
	const double r = v * (1 - s * (1 - f));
	switch (i % 6) {
	case 0: return { v, r, p };
	case 1: return { q, v, p };
	case 2: return { p, v, r };
	case 3: return { p, q, v };
	case 4: return { r, p, v };
	default: return { v, p, q };
	}
}

// -------------------------------------------------------------------- effects

using Frame = QVector<Rgb>;

Frame fxStatic(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sc = pr.param(QStringLiteral("scale"), 1.0);
	const double sp = pr.param(QStringLiteral("speed"), 0.0);
	Frame out(n);
	for (int i = 0; i < n; ++i)
		out[i] = palAt(pal, double(i) / n * sc + t * sp);
	return out;
}

Frame fxGradient(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sc = pr.param(QStringLiteral("scale"), 1.0);
	const double sp = pr.param(QStringLiteral("speed"), 0.02);
	Frame out(n);
	for (int i = 0; i < n; ++i)
		out[i] = palAt(pal, double(i) / n * sc + t * sp);
	return out;
}

Frame fxBreathe(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sp = pr.param(QStringLiteral("speed"), 0.02);
	const double period = pr.param(QStringLiteral("period"), 9.0);
	const double spread = pr.param(QStringLiteral("scale"), 0.15);
	const double depth = pr.param(QStringLiteral("depth"), 0.45);
	const double k = 1 - depth + depth * (0.5 - 0.5 * std::cos(Tau * t / period));
	Frame out(n);
	for (int i = 0; i < n; ++i)
		out[i] = scale(palAt(pal, t * sp + double(i) / n * spread), k);
	return out;
}

Frame fxAurora(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sp = pr.param(QStringLiteral("speed"), 0.08);
	const double sc = pr.param(QStringLiteral("scale"), 3.0);
	const double floorLevel = pr.param(QStringLiteral("floor"), 0.25);
	Frame out(n);
	for (int i = 0; i < n; ++i) {
		const double p = double(i) / n;
		const double h = cycNoise(p, t, sc, sp, 1) * 0.7 + cycNoise(p, t, sc * 2.3, -sp * 1.4, 2) * 0.3;
		double v = cycNoise(p, t, sc * 1.3, sp * 1.7, 3);
		v = floorLevel + (1 - floorLevel) * (v * v * (3 - 2 * v));
		out[i] = scale(palAt(pal, (h - 0.15) * 1.4, false), v);
	}
	return out;
}

Frame fxOcean(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sp = pr.param(QStringLiteral("speed"), 0.05);
	const double sc = pr.param(QStringLiteral("scale"), 2.0);
	const QVector<Rgb> basePal = pal.size() > 2 ? pal.mid(0, pal.size() - 1) : pal;
	Frame out(n);
	for (int i = 0; i < n; ++i) {
		const double p = double(i) / n;
		const Rgb base = palAt(basePal, cycNoise(p, t, sc, sp, 4), false);
		const double w = 0.5 + 0.25 * std::sin(Tau * (p * 2 - t * sp * 1.2)) + 0.25 * std::sin(Tau * (p * 3 + t * sp * 0.8) + 1.3);
		const double crest = std::max(0.0, w - 0.72) / 0.28;
		const Rgb c = mix(base, pal.last(), crest * 0.8);
		out[i] = scale(c, 0.45 + 0.55 * w);
	}
	return out;
}

Frame fxCandle(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sp = pr.param(QStringLiteral("speed"), 1.0);
	Frame out(n);
	for (int i = 0; i < n; ++i) {
		const double p = double(i) / n;
		const double hue = cycNoise(p, t, 4.0, 0.15 * sp, 5);
		const double slow = noise(t * 0.9 * sp + i * 0.37, 6);
		const double fast = noise(t * 6.0 * sp + i * 1.91, 7);
		const double k = 0.55 + 0.33 * slow + 0.12 * fast;
		out[i] = scale(palAt(pal, hue, false), k);
	}
	return out;
}

Frame fxTwinkle(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sp = pr.param(QStringLiteral("speed"), 1.0);
	const double density = pr.param(QStringLiteral("density"), 10); // higher = rarer sparkles
	const double baseK = pr.param(QStringLiteral("floor"), 0.35);
	const int len = pal.size();
	Frame out(n);
	for (int i = 0; i < n; ++i) {
		const double p = double(i) / n;
		const Rgb base = scale(pal[0], baseK * (0.8 + 0.4 * cycNoise(p, t, 3, 0.03, 8)));
		const double rate = (0.15 + 0.25 * hash01(i * 3 + 1)) * sp;
		const double phase = hash01(i * 3 + 2) * Tau;
		const double s = std::pow(std::max(0.0, std::sin(t * rate * Tau / 4 + phase)), density);
		const Rgb star = len > 1
			? pal[1 + static_cast<int>(hash01(i * 3 + 3) * (len - 1)) % std::max(1, len - 1)]
			: pal[0];
		out[i] = mix(base, star, s);
	}
	return out;
}

Frame fxOrbit(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sp = pr.param(QStringLiteral("speed"), 0.03);
	const double width = pr.param(QStringLiteral("scale"), 0.12);
	const int len = pal.size();
	const Rgb bg = scale(pal[0], pr.param(QStringLiteral("floor"), 0.4));
	const struct { double pos; Rgb color; } spots[2] = {
		{ t * sp, pal[1 % len] },
		{ 0.5 - t * sp * 0.7, pal[2 % len] },
	};
	Frame out(n);
	for (int i = 0; i < n; ++i) {
		const double p = double(i) / n;
		Rgb c = bg;
		for (const auto & spot : spots) {
			const double d = std::fabs(pymod(p - spot.pos + 0.5, 1.0) - 0.5);
			const double k = std::exp(-std::pow(d / width, 2));
			c = mix(c, spot.color, k);
		}
		out[i] = c;
	}
	return out;
}

Frame fxRainbow(int n, double t, const Preset & pr, const QVector<Rgb> &)
{
	const double sp = pr.param(QStringLiteral("speed"), 0.01);
	const double sat = pr.param(QStringLiteral("saturation"), 0.65);
	const double sc = pr.param(QStringLiteral("scale"), 1.0);
	Frame out(n);
	for (int i = 0; i < n; ++i)
		out[i] = hsv(double(i) / n * sc + t * sp, sat, 1.0);
	return out;
}

Frame fxLava(int n, double t, const Preset & pr, const QVector<Rgb> & pal)
{
	const double sp = pr.param(QStringLiteral("speed"), 0.04);
	const double sc = pr.param(QStringLiteral("scale"), 2.5);
	Frame out(n);
	for (int i = 0; i < n; ++i) {
		const double p = double(i) / n;
		double h = cycNoise(p, t, sc, sp, 9) * 0.6 + cycNoise(p, t, sc * 0.5, -sp * 0.6, 10) * 0.4;
		h = h * h * (3 - 2 * h);
		const double v = 0.55 + 0.45 * cycNoise(p, t, sc * 1.7, sp * 1.3, 11);
		out[i] = scale(palAt(pal, h, false), v);
	}
	return out;
}

using EffectFn = Frame (*)(int, double, const Preset &, const QVector<Rgb> &);

struct EffectEntry {
	const char * name;
	EffectFn fn;
};

const EffectEntry Effects[] = {
	{ "static", fxStatic },
	{ "gradient", fxGradient },
	{ "breathe", fxBreathe },
	{ "aurora", fxAurora },
	{ "ocean", fxOcean },
	{ "candle", fxCandle },
	{ "twinkle", fxTwinkle },
	{ "orbit", fxOrbit },
	{ "rainbow", fxRainbow },
	{ "lava", fxLava },
};

} // namespace

Rgb mix(const Rgb & c1, const Rgb & c2, double k)
{
	// mixing squared values avoids greyish zones between two vivid colors
	return {
		std::sqrt(std::max(0.0, c1.r * c1.r * (1 - k) + c2.r * c2.r * k)),
		std::sqrt(std::max(0.0, c1.g * c1.g * (1 - k) + c2.g * c2.g * k)),
		std::sqrt(std::max(0.0, c1.b * c1.b * (1 - k) + c2.b * c2.b * k)),
	};
}

QStringList effectNames()
{
	QStringList names;
	for (const EffectEntry & e : Effects)
		names << QLatin1String(e.name);
	return names;
}

QVector<Rgb> render(int n, double t, const Preset & preset)
{
	if (n <= 0)
		return {};
	if (preset.palette.isEmpty())
		return QVector<Rgb>(n);

	EffectFn fn = fxGradient;
	for (const EffectEntry & e : Effects) {
		if (preset.effect == QLatin1String(e.name)) {
			fn = e.fn;
			break;
		}
	}
	const double k = preset.param(QStringLiteral("brightness"), 1.0);
	QVector<Rgb> out = fn(n, t, preset, preset.palette);
	for (Rgb & c : out)
		c = scale(c, k);
	return out;
}

bool parseHexColor(const QString & hex, Rgb & out)
{
	QString h = hex.trimmed();
	if (h.startsWith(QLatin1Char('#')))
		h.remove(0, 1);
	if (h.size() == 3)
		h = QString(h[0]) + h[0] + h[1] + h[1] + h[2] + h[2];
	if (h.size() != 6)
		return false;
	bool okR, okG, okB;
	const int r = h.mid(0, 2).toInt(&okR, 16);
	const int g = h.mid(2, 2).toInt(&okG, 16);
	const int b = h.mid(4, 2).toInt(&okB, 16);
	if (!(okR && okG && okB))
		return false;
	out = { r / 255.0, g / 255.0, b / 255.0 };
	return true;
}

bool Preset::fromJson(const QJsonObject & json, Preset & preset, QString * error)
{
	auto fail = [error](const QString & reason) {
		if (error)
			*error = reason;
		return false;
	};

	Preset p;
	p.name = json.value(QStringLiteral("name")).toString().trimmed();
	if (p.name.isEmpty())
		return fail(QStringLiteral("missing name"));
	p.effect = json.value(QStringLiteral("effect")).toString(QStringLiteral("gradient"));

	for (const QJsonValue & tag : json.value(QStringLiteral("tags")).toArray())
		p.tags << tag.toString();

	for (const QJsonValue & color : json.value(QStringLiteral("palette")).toArray()) {
		Rgb rgb;
		if (!parseHexColor(color.toString(), rgb))
			return fail(QStringLiteral("bad color \"%1\"").arg(color.toString()));
		p.palette << rgb;
	}
	if (p.palette.isEmpty())
		return fail(QStringLiteral("empty palette"));

	for (auto it = json.begin(); it != json.end(); ++it)
		if (it.value().isDouble())
			p.params.insert(it.key(), it.value().toDouble());

	preset = p;
	return true;
}

}
