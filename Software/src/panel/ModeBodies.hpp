/*
 * ModeBodies.hpp
 *
 * The part of the Home tab under the mode selector, one per mode. Each body
 * reads and writes Settings directly; updateFromSettings() refreshes it
 * (panel shown, profile switched).
 */

#pragma once

#include <QList>

#include "PanelWidgets.hpp"

#ifdef SOUNDVIZ_SUPPORT
#include "SoundManagerBase.hpp"
#endif

namespace Panel
{

// Shared "More options" behaviour: essentials first, the rest folded away
class ModeBody : public ScrollBody
{
	Q_OBJECT
public:
	explicit ModeBody(QWidget * parent = nullptr);
public slots:
	virtual void updateFromSettings() = 0;
protected:
	// Adds the "More options" link and returns the layout of the folded part
	QVBoxLayout * addMoreOptions();
	// Label on the left, widget on the right
	void addRow(QVBoxLayout * layout, const QString & label, QWidget * widget);
	// Indents a widget under a choice
	QWidget * indented(QWidget * widget);
	void addSection(QVBoxLayout * layout, const QString & title, bool first = false);
	bool m_updating = false;
};

class ScreenGrabbingBody : public ModeBody
{
	Q_OBJECT
public:
	explicit ScreenGrabbingBody(QWidget * parent = nullptr);
public slots:
	void updateFromSettings() override;
	void hideLedZones();
signals:
	void ledZonesRequested(bool visible);
	void ledZonesWhiteRequested(bool white);
private:
	void setResponsivenessItems(int slowdown);
	void applyEyeCareState();

	SliderRow * m_boost;
	DropDown * m_responsiveness;
	ToggleSwitch * m_average;
	RadioChoice * m_keepSubtle;
	RadioChoice * m_turnOff;
	SliderRow * m_sensitivity;
	DropDown * m_captureMethod;
	ToggleSwitch * m_dxHook = nullptr;
	ToggleSwitch * m_dx9 = nullptr;
	SliderRow * m_interval;
	ToggleSwitch * m_followScreenFilters;
	ToggleSwitch * m_colorTemperature;
	SliderRow * m_temperature;
	SliderRow * m_gamma;
	ToggleSwitch * m_showZones;
	ToggleSwitch * m_whiteZones;
};

class MoodLampBody : public ModeBody
{
	Q_OBJECT
public:
	explicit MoodLampBody(QWidget * parent = nullptr);
public slots:
	void updateFromSettings() override;
private:
	void pickCustomColor();
	void updateEffectHint();

	RadioChoice * m_oneColor;
	ColorSwatchRow * m_swatches;
	RadioChoice * m_cycle;
	SliderRow * m_speed;
	DropDown * m_effect;
	QLabel * m_effectHint;
};

#ifdef SOUNDVIZ_SUPPORT
class SoundVizBody : public ModeBody
{
	Q_OBJECT
public:
	explicit SoundVizBody(QWidget * parent = nullptr);
public slots:
	void updateFromSettings() override;
	void setDevices(const QList<SoundManagerDeviceInfo> & devices, int recommended);
	void setVisualizers(const QList<SoundManagerVisualizerInfo> & visualizers, int recommended);
signals:
	void listsRequested();
protected:
	void showEvent(QShowEvent * event) override;
private:
	void pickColor(ColorDot * dot, bool isMax);

	DropDown * m_device;
	DropDown * m_visualizer;
	RadioChoice * m_range;
	ColorDot * m_quietColor;
	ColorDot * m_loudColor;
	QWidget * m_rangeRow;
	RadioChoice * m_cycle;
	SliderRow * m_speed;
	QLabel * m_smoothnessHint;
	int m_recommendedDevice = -1;
	int m_recommendedVisualizer = -1;
};
#endif

}
