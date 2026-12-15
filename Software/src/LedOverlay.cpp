/*
 * LedOverlay.cpp
 */

#include "LedOverlay.hpp"

#include <QtMath>
#include <algorithm>

namespace LedOverlay
{

bool parse(const QByteArray & text, int maxLeds, QList<Pixel> & pixels)
{
	pixels.clear();
	const QList<QByteArray> entries = text.split(';');
	for (const QByteArray & rawEntry : entries) {
		const QByteArray entry = rawEntry.trimmed();
		if (entry.isEmpty())
			continue; // trailing ';'
		const int dash = entry.indexOf('-');
		if (dash <= 0)
			return false;
		bool ok = false;
		const int number = entry.left(dash).toInt(&ok);
		if (!ok || number < 1 || number > maxLeds)
			return false;
		const QList<QByteArray> values = entry.mid(dash + 1).split(',');
		if (values.size() != 3 && values.size() != 4)
			return false;
		int channel[4] = { 0, 0, 0, 255 };
		for (int i = 0; i < values.size(); ++i) {
			channel[i] = values[i].trimmed().toInt(&ok);
			if (!ok || channel[i] < 0 || channel[i] > 255)
				return false;
		}
		Pixel pixel;
		pixel.index = number - 1;
		pixel.color = qRgb(channel[0], channel[1], channel[2]);
		pixel.alpha = channel[3];
		pixels << pixel;
	}
	return true;
}

QRgb blend(QRgb base, QRgb over, int alpha)
{
	if (alpha >= 255)
		return over;
	if (alpha <= 0)
		return base;
	const double k = alpha / 255.0;
	auto channel = [k](int a, int b) {
		const double x = a / 255.0;
		const double y = b / 255.0;
		return qBound(0, int(qSqrt(x * x * (1 - k) + y * y * k) * 255 + 0.5), 255);
	};
	return qRgb(channel(qRed(base), qRed(over)), channel(qGreen(base), qGreen(over)), channel(qBlue(base), qBlue(over)));
}

QList<QRgb> compose(const QList<QRgb> & base, const QList<Layer> & layers, QList<quint8> & mask)
{
	QList<QRgb> out = base;
	mask = QList<quint8>(base.size(), NotOverlaid);

	QList<const Layer *> ordered;
	for (const Layer & layer : layers)
		ordered << &layer;
	std::sort(ordered.begin(), ordered.end(), [](const Layer * a, const Layer * b) { return a->sequence < b->sequence; });

	for (const Layer * layer : std::as_const(ordered)) {
		for (const Pixel & pixel : layer->pixels) {
			if (pixel.index < 0 || pixel.index >= out.size() || pixel.alpha <= 0)
				continue;
			out[pixel.index] = blend(out[pixel.index], pixel.color, pixel.alpha);
			mask[pixel.index] = layer->followBrightness ? OverlaidFollowBrightness : OverlaidFixedBrightness;
		}
	}
	return out;
}

}
