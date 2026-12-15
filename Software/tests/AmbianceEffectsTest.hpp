/*
 * AmbianceEffectsTest.hpp
 *
 * Checks that the C++ ambiance effects match the Python reference
 * (tests/ambiance/golden.json, made by tests/ambiance/make_golden.py).
 */

#pragma once

#include <QObject>

class AmbianceEffectsTest : public QObject
{
	Q_OBJECT
private Q_SLOTS:
	void matchesPythonReference();
	void seedPresetsAreValid();
	void parsesHexColors();
	void rejectsBadPresets();
};
