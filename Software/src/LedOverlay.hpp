/*
 * LedOverlay.hpp
 *
 * The API overlay: a few LEDs set on top of whatever the current mode (or an
 * API lock holder) shows. LedDeviceManager adds it just before the device, so
 * it applies in every mode, while the lights are off, and without the lock.
 */

#pragma once

#include <QList>
#include <QMetaType>
#include <QRgb>

namespace LedOverlay
{

struct Pixel
{
	int index = 0;        // 0-based LED index
	QRgb color = 0;
	int alpha = 255;      // 0 = invisible, 255 = covers the LED
};

// How the device must treat one LED of the frame it receives
enum MaskValue : quint8 {
	NotOverlaid = 0,
	OverlaidFollowBrightness = 1,   // skips the dark-scene threshold only
	OverlaidFixedBrightness = 2,    // also ignores the overall brightness slider
};

struct Layer
{
	QList<Pixel> pixels;
	bool followBrightness = true;
	quint64 sequence = 0;   // the most recently updated layer is drawn last
};

// Parses "1-255,0,0;2-255,0,0,128;" (LED numbers from 1, like setcolor; the
// fourth number is an optional alpha). Returns false on any malformed entry.
bool parse(const QByteArray & text, int maxLeds, QList<Pixel> & pixels);

// Perceptual (squared) mix, the same as the ambiance crossfades
QRgb blend(QRgb base, QRgb over, int alpha);

// Draws the layers over base; mask gets one MaskValue per LED
QList<QRgb> compose(const QList<QRgb> & base, const QList<Layer> & layers, QList<quint8> & mask);

}

Q_DECLARE_METATYPE(LedOverlay::Pixel)
