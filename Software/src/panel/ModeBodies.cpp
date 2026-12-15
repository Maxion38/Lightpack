/*
 * ModeBodies.cpp
 */

#include "ModeBodies.hpp"

#include <QButtonGroup>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>
#include <QtMath>

#include "MoodLamp.hpp"
#include "Settings.hpp"

using namespace SettingsScope;

namespace Panel
{

namespace
{
	constexpr int IndentWidth = 34; // aligns indented settings with the text of a choice

	struct Responsiveness {
		const char * name;
		int slowdownMs;
	};
	// Grab interval presets; any other value shows as "Custom"
	const Responsiveness ResponsivenessPresets[] = {
		{ QT_TRANSLATE_NOOP("Panel", "Eco"), 100 },
		{ QT_TRANSLATE_NOOP("Panel", "Balanced"), 50 },
		{ QT_TRANSLATE_NOOP("Panel", "Fluid"), 25 },
	};

	QString fpsText(int slowdownMs)
	{
		return QObject::tr("%1 FPS").arg(qRound(1000.0 / qMax(1, slowdownMs)));
	}
}

// -------------------------------------------------------------------- ModeBody

ModeBody::ModeBody(QWidget * parent)
	: ScrollBody(parent)
{
}

void ModeBody::addSection(QVBoxLayout * layout, const QString & title, bool first)
{
	if (!first)
		layout->addSpacing(18);
	layout->addWidget(new SectionHeader(title, this));
	layout->addSpacing(4);
}

void ModeBody::addRow(QVBoxLayout * layout, const QString & label, QWidget * widget)
{
	auto * row = new QHBoxLayout();
	row->setSpacing(12);
	row->addWidget(new QLabel(label, this));
	row->addStretch(1);
	row->addWidget(widget);
	layout->addLayout(row);
}

QWidget * ModeBody::indented(QWidget * widget)
{
	auto * holder = new QWidget(this);
	auto * layout = new QHBoxLayout(holder);
	layout->setContentsMargins(IndentWidth, 0, 0, 0);
	layout->addWidget(widget);
	return holder;
}

QVBoxLayout * ModeBody::addMoreOptions()
{
	QVBoxLayout * layout = contentLayout();
	layout->addSpacing(10);
	auto * link = new LinkButton(tr("More options"), this);
	layout->addWidget(link, 0, Qt::AlignHCenter);

	auto * folded = new QWidget(this);
	auto * foldedLayout = new QVBoxLayout(folded);
	foldedLayout->setContentsMargins(0, 0, 0, 0);
	foldedLayout->setSpacing(layout->spacing());
	folded->setVisible(false);
	layout->addWidget(folded);

	connect(link, &LinkButton::clicked, this, [link, folded]() {
		folded->setVisible(!folded->isVisible());
		link->setText(folded->isVisible() ? tr("Fewer options") : tr("More options"));
		link->setFixedSize(link->sizeHint());
	});
	link->setFixedSize(link->sizeHint());
	return foldedLayout;
}

// ---------------------------------------------------------- ScreenGrabbingBody

ScreenGrabbingBody::ScreenGrabbingBody(QWidget * parent)
	: ModeBody(parent)
{
	QVBoxLayout * layout = contentLayout();

	// --- General
	addSection(layout, tr("General"), true);
	m_boost = new SliderRow(tr("Brightness Boost"), SettingsScope::Profile::Grab::OverBrightenMin,
							SettingsScope::Profile::Grab::OverBrightenMax, this);
	layout->addWidget(m_boost);

	m_responsiveness = new DropDown(this);
	m_responsiveness->setFixedWidth(160);
	addRow(layout, tr("Responsiveness"), m_responsiveness);

	m_average = new ToggleSwitch(tr("Average color on all LEDs"), this);
	layout->addWidget(m_average);

	// --- In dark scenes: the choice first, the threshold below applies to both
	addSection(layout, tr("In dark scenes"));
	m_keepSubtle = new RadioChoice(tr("Keep subtle lights"), tr("recommended"), this);
	m_turnOff = new RadioChoice(tr("Turn LEDs off"), QString(), this);
	auto * darkGroup = new QButtonGroup(this);
	darkGroup->addButton(m_keepSubtle);
	darkGroup->addButton(m_turnOff);
	layout->addWidget(m_keepSubtle);
	layout->addWidget(m_turnOff);
	m_sensitivity = new SliderRow(tr("Sensitivity"), SettingsScope::Profile::Grab::LuminosityThresholdMin,
								  SettingsScope::Profile::Grab::LuminosityThresholdMax, this);
	layout->addWidget(m_sensitivity);

	// --- Folded away
	QVBoxLayout * more = addMoreOptions();

	addSection(more, tr("Capture"));
	m_captureMethod = new DropDown(this);
	QList<DropDown::Item> methods;
#ifdef DDUPL_GRAB_SUPPORT
	methods << DropDown::Item{ tr("Desktop Duplication"), tr("recommended"), int(Grab::GrabberTypeDDupl) };
#endif
#ifdef WINAPI_GRAB_SUPPORT
	methods << DropDown::Item{ tr("Windows GDI"), tr("compatible"), int(Grab::GrabberTypeWinAPI) };
#endif
#ifdef X11_GRAB_SUPPORT
	methods << DropDown::Item{ tr("X11"), QString(), int(Grab::GrabberTypeX11) };
#endif
#ifdef MAC_OS_AV_GRAB_SUPPORT
	methods << DropDown::Item{ tr("AVFoundation"), QString(), int(Grab::GrabberTypeMacAVFoundation) };
#endif
#ifdef MAC_OS_CG_GRAB_SUPPORT
	methods << DropDown::Item{ tr("Core Graphics"), QString(), int(Grab::GrabberTypeMacCoreGraphics) };
#endif
	m_captureMethod->setItems(methods);
	m_captureMethod->setFixedWidth(m_captureMethod->sizeHint().width());
	addRow(more, tr("Capture method"), m_captureMethod);
	more->addWidget(makeHint(tr("Change it only if the LEDs stay black or lag behind the screen."), this));

#ifdef D3D10_GRAB_SUPPORT
	m_dxHook = new ToggleSwitch(tr("Capture DirectX games directly"), this);
	more->addWidget(m_dxHook);
	m_dx9 = new ToggleSwitch(tr("Also older DirectX 9 games"), this);
	more->addWidget(indented(m_dx9));
	more->addWidget(makeHint(tr("Helps with some fullscreen games. DirectX 9 costs more performance."), this));
#endif

	m_interval = new SliderRow(tr("Capture every"), 5, 200, this);
	m_interval->setValueFormatter([](int ms) { return tr("%1 ms").arg(ms); });
	more->addWidget(m_interval);

	addSection(more, tr("Color correction"));
	m_followScreenFilters = new ToggleSwitch(tr("Follow screen color filters"), this);
	more->addWidget(m_followScreenFilters);
	more->addWidget(makeHint(tr("Warms the LEDs like f.lux or Night light warm your screen."), this));
	m_colorTemperature = new ToggleSwitch(tr("Set my own color temperature"), this);
	more->addWidget(m_colorTemperature);
	m_temperature = new SliderRow(tr("Temperature"), SettingsScope::Profile::Grab::ColorTemperatureMin,
								  SettingsScope::Profile::Grab::ColorTemperatureMax, this);
	m_temperature->slider()->setSingleStep(100);
	m_temperature->slider()->setPageStep(500);
	m_temperature->setValueFormatter([](int k) { return tr("%1 K").arg(k); });
	more->addWidget(m_temperature);
	m_gamma = new SliderRow(tr("Gamma"), 5, 1000, this);
	m_gamma->setValueFormatter([](int v) { return QString::number(v / 100.0, 'f', 2); });
	more->addWidget(m_gamma);

	addSection(more, tr("LED positions"));
	m_showZones = new ToggleSwitch(tr("Show LED zones on screen"), this);
	more->addWidget(m_showZones);
	more->addWidget(makeHint(tr("Drag and resize the zones so each one covers the part of the screen its LED lights."), this));
	m_whiteZones = new ToggleSwitch(tr("Light all LEDs in white"), this);
	more->addWidget(indented(m_whiteZones));

	layout->addStretch(1);

	// --- Wiring
	connect(m_boost, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setGrabOverBrighten(v);
	});
	connect(m_responsiveness, &DropDown::activated, this, [this](const QVariant & data) {
		Settings::setGrabSlowdown(data.toInt());
		updateFromSettings();
	});
	connect(m_average, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setGrabAvgColorsEnabled(on);
	});
	connect(m_keepSubtle, &RadioChoice::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setMinimumLuminosityEnabled(on);
	});
	connect(m_sensitivity, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setLuminosityThreshold(v);
	});
	connect(m_captureMethod, &DropDown::activated, this, [](const QVariant & data) {
		Settings::setGrabberType(static_cast<Grab::GrabberType>(data.toInt()));
	});
#ifdef D3D10_GRAB_SUPPORT
	connect(m_dxHook, &ToggleSwitch::toggled, this, [this](bool on) {
		m_dx9->setEnabled(on);
		if (!m_updating) Settings::setDx1011GrabberEnabled(on);
	});
	connect(m_dx9, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setDx9GrabbingEnabled(on);
	});
#endif
	connect(m_interval, &SliderRow::valueChanged, this, [this](int ms) {
		if (m_updating)
			return;
		Settings::setGrabSlowdown(ms);
		setResponsivenessItems(ms);
	});
	// The two kinds of color correction exclude each other, as in the classic window
	connect(m_followScreenFilters, &ToggleSwitch::toggled, this, [this](bool on) {
		if (m_updating) return;
		Settings::setGrabApplyBlueLightReductionEnabled(on);
		if (on && Settings::isGrabApplyColorTemperatureEnabled())
			Settings::setGrabApplyColorTemperatureEnabled(false);
		updateFromSettings();
	});
	connect(m_colorTemperature, &ToggleSwitch::toggled, this, [this](bool on) {
		if (m_updating) return;
		Settings::setGrabApplyColorTemperatureEnabled(on);
		if (on && Settings::isGrabApplyBlueLightReductionEnabled())
			Settings::setGrabApplyBlueLightReductionEnabled(false);
		updateFromSettings();
	});
	connect(m_temperature, &SliderRow::valueChanged, this, [this](int k) {
		if (!m_updating) Settings::setGrabColorTemperature(k);
	});
	connect(m_gamma, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setGrabGamma(v / 100.0);
	});
	connect(m_showZones, &ToggleSwitch::toggled, this, [this](bool on) {
		m_whiteZones->setEnabled(on);
		emit ledZonesWhiteRequested(m_whiteZones->isChecked());
		emit ledZonesRequested(on);
	});
	connect(m_whiteZones, &ToggleSwitch::toggled, this, &ScreenGrabbingBody::ledZonesWhiteRequested);
	connect(Settings::settingsSingleton(), &Settings::lightpackModeChanged, this, [this](Lightpack::Mode mode) {
		if (mode != Lightpack::AmbilightMode)
			hideLedZones();
	});

	m_whiteZones->setEnabled(false);
	updateFromSettings();
}

void ScreenGrabbingBody::setResponsivenessItems(int slowdown)
{
	QList<DropDown::Item> items;
	bool isPreset = false;
	for (const Responsiveness & preset : ResponsivenessPresets) {
		items << DropDown::Item{ QCoreApplication::translate("Panel", preset.name), fpsText(preset.slowdownMs), preset.slowdownMs };
		isPreset = isPreset || preset.slowdownMs == slowdown;
	}
	if (!isPreset)
		items << DropDown::Item{ tr("Custom"), fpsText(slowdown), slowdown };
	m_responsiveness->setItems(items);
	m_responsiveness->setCurrentData(slowdown);
}

void ScreenGrabbingBody::updateFromSettings()
{
	m_updating = true;
	m_boost->setValue(Settings::getGrabOverBrighten());
	const int slowdown = Settings::getGrabSlowdown();
	setResponsivenessItems(slowdown);
	m_interval->setValue(slowdown);
	m_average->setChecked(Settings::isGrabAvgColorsEnabled());
	(Settings::isMinimumLuminosityEnabled() ? m_keepSubtle : m_turnOff)->setChecked(true);
	m_sensitivity->setValue(Settings::getLuminosityThreshold());

	m_captureMethod->setCurrentData(int(Settings::getGrabberType()));
#ifdef D3D10_GRAB_SUPPORT
	m_dxHook->setChecked(Settings::isDx1011GrabberEnabled());
	m_dx9->setChecked(Settings::isDx9GrabbingEnabled());
	m_dx9->setEnabled(m_dxHook->isChecked());
#endif

	m_followScreenFilters->setChecked(Settings::isGrabApplyBlueLightReductionEnabled());
	m_colorTemperature->setChecked(Settings::isGrabApplyColorTemperatureEnabled());
	m_temperature->setValue(Settings::getGrabColorTemperature());
	m_gamma->setValue(qRound(Settings::getGrabGamma() * 100));
	applyEyeCareState();
	m_updating = false;
}

void ScreenGrabbingBody::applyEyeCareState()
{
	const bool custom = m_colorTemperature->isChecked();
	m_temperature->setEnabled(custom);
	m_gamma->setEnabled(custom);
}

void ScreenGrabbingBody::hideLedZones()
{
	if (m_showZones->isChecked())
		m_showZones->setChecked(false);
}

// ----------------------------------------------------------------- MoodLampBody

MoodLampBody::MoodLampBody(QWidget * parent)
	: ModeBody(parent)
{
	QVBoxLayout * layout = contentLayout();

	addSection(layout, tr("Color"), true);
	m_oneColor = new RadioChoice(tr("One color"), QString(), this);
	m_cycle = new RadioChoice(tr("Cycle through colors"), QString(), this);
	auto * group = new QButtonGroup(this);
	group->addButton(m_oneColor);
	group->addButton(m_cycle);

	m_swatches = new ColorSwatchRow({
		QColor(0xFF, 0xC9, 0x8A), // warm white
		QColor(0xFF, 0x8A, 0x00), // amber
		QColor(0xFF, 0x2A, 0x1A), // red
		QColor(0xFF, 0x3D, 0x9A), // pink
		QColor(0x8A, 0x3D, 0xFF), // purple
		QColor(0x2E, 0x6B, 0xFF), // blue
		QColor(0x00, 0xD1, 0xE0), // cyan
		QColor(0x2E, 0xE0, 0x6A), // green
	}, this);
	m_swatches->setToolTip(tr("Click a color to use it, or + for any color"));

	m_speed = new SliderRow(tr("Speed"), SettingsScope::Profile::MoodLamp::SpeedMin,
							SettingsScope::Profile::MoodLamp::SpeedMax, this);

	layout->addWidget(m_oneColor);
	layout->addWidget(indented(m_swatches));
	layout->addWidget(m_cycle);
	layout->addWidget(indented(m_speed));

	addSection(layout, tr("Animation"));
	m_effect = new DropDown(this);
	QList<MoodLampLampInfo> lamps;
	int recommended = 0;
	MoodLampBase::populateNameList(lamps, recommended);
	QList<DropDown::Item> items;
	for (const MoodLampLampInfo & lamp : lamps) {
		// friendlier names for the built-in lamps
		QString name = lamp.name;
		if (name.startsWith(QLatin1String("Static")))
			name = tr("Steady");
		else if (name == QLatin1String("RGB is Life"))
			name = tr("Rainbow");
		else if (name == QLatin1String("Fire"))
			name = tr("Fire");
		items << DropDown::Item{ name, QString(), lamp.id };
	}
	m_effect->setItems(items);
	m_effect->setFixedWidth(160);
	addRow(layout, tr("Effect"), m_effect);
	m_effectHint = makeHint(QString(), this);
	layout->addWidget(m_effectHint);
	layout->addStretch(1);

	connect(m_swatches, &ColorSwatchRow::colorPicked, this, [](const QColor & color) {
		Settings::setMoodLampColor(color);
		Settings::setMoodLampLiquidMode(false);
	});
	connect(m_swatches, &ColorSwatchRow::colorPicked, this, &MoodLampBody::updateFromSettings);
	connect(m_swatches, &ColorSwatchRow::customRequested, this, &MoodLampBody::pickCustomColor);
	connect(m_oneColor, &RadioChoice::toggled, this, [this](bool on) {
		if (m_updating) return;
		Settings::setMoodLampLiquidMode(!on);
		updateFromSettings();
	});
	connect(m_speed, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setMoodLampSpeed(v);
	});
	connect(m_effect, &DropDown::activated, this, [this](const QVariant & id) {
		Settings::setMoodLampLamp(id.toInt());
		updateEffectHint();
	});

	updateFromSettings();
}

void MoodLampBody::pickCustomColor()
{
	const QColor before = Settings::getMoodLampColor();
	const bool wasCycling = Settings::isMoodLampLiquidMode();
	Settings::setMoodLampLiquidMode(false);
	const QColor chosen = pickColor(this, before, [](const QColor & c) { Settings::setMoodLampColor(c); });
	if (chosen.isValid())
		Settings::setMoodLampColor(chosen);
	else
		Settings::setMoodLampLiquidMode(wasCycling);
	updateFromSettings();
}

void MoodLampBody::updateEffectHint()
{
	QList<MoodLampLampInfo> lamps;
	int recommended = 0;
	MoodLampBase::populateNameList(lamps, recommended);
	QString hint;
	for (const MoodLampLampInfo & lamp : lamps) {
		if (lamp.id != m_effect->currentData().toInt())
			continue;
		if (lamp.name == QLatin1String("Fire"))
			hint = tr("Flames flicker in your color.");
		else if (lamp.name == QLatin1String("RGB is Life"))
			hint = tr("Colors spin around the screen, starting from yours.");
	}
	m_effectHint->setText(hint);
	m_effectHint->setVisible(!hint.isEmpty());
}

void MoodLampBody::updateFromSettings()
{
	m_updating = true;
	const bool cycling = Settings::isMoodLampLiquidMode();
	(cycling ? m_cycle : m_oneColor)->setChecked(true);
	m_swatches->setCurrent(cycling ? QColor() : Settings::getMoodLampColor());
	m_speed->setValue(Settings::getMoodLampSpeed());
	// the speed only matters while cycling
	m_speed->setEnabled(cycling);
	m_effect->setCurrentData(Settings::getMoodLampLamp());
	updateEffectHint();
	m_updating = false;
}

// ----------------------------------------------------------------- SoundVizBody

#ifdef SOUNDVIZ_SUPPORT

SoundVizBody::SoundVizBody(QWidget * parent)
	: ModeBody(parent)
{
	QVBoxLayout * layout = contentLayout();

	addSection(layout, tr("Sound"), true);
	layout->addWidget(new QLabel(tr("Listen to"), this));
	m_device = new DropDown(this);
	m_device->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	m_device->setMinimumWidth(10);
	layout->addWidget(m_device);
	m_visualizer = new DropDown(this);
	m_visualizer->setFixedWidth(180);
	addRow(layout, tr("Style"), m_visualizer);

	addSection(layout, tr("Colors"));
	m_range = new RadioChoice(tr("From quiet to loud"), QString(), this);
	m_cycle = new RadioChoice(tr("Cycle through colors"), QString(), this);
	auto * group = new QButtonGroup(this);
	group->addButton(m_range);
	group->addButton(m_cycle);

	m_rangeRow = new QWidget(this);
	auto * rangeLayout = new QHBoxLayout(m_rangeRow);
	rangeLayout->setContentsMargins(0, 0, 0, 0);
	rangeLayout->setSpacing(8);
	m_quietColor = new ColorDot(m_rangeRow);
	m_quietColor->setToolTip(tr("Color when it is quiet"));
	m_loudColor = new ColorDot(m_rangeRow);
	m_loudColor->setToolTip(tr("Color when it is loud"));
	auto * quietLabel = new QLabel(tr("Quiet"), m_rangeRow);
	quietLabel->setObjectName(QStringLiteral("hint"));
	auto * loudLabel = new QLabel(tr("Loud"), m_rangeRow);
	loudLabel->setObjectName(QStringLiteral("hint"));
	rangeLayout->addWidget(quietLabel);
	rangeLayout->addWidget(m_quietColor);
	rangeLayout->addSpacing(18);
	rangeLayout->addWidget(loudLabel);
	rangeLayout->addWidget(m_loudColor);
	rangeLayout->addStretch(1);

	m_speed = new SliderRow(tr("Speed"), SettingsScope::Profile::SoundVisualizer::LiquidSpeedMin,
							SettingsScope::Profile::SoundVisualizer::LiquidSpeedMax, this);

	layout->addWidget(m_range);
	layout->addWidget(indented(m_rangeRow));
	layout->addWidget(m_cycle);
	layout->addWidget(indented(m_speed));

	m_smoothnessHint = makeHint(tr("Works best with little smoothing (10 recommended, in Settings › More options)."), this);
	layout->addWidget(m_smoothnessHint);
	layout->addStretch(1);

	connect(m_device, &DropDown::activated, this, [](const QVariant & id) {
		Settings::setSoundVisualizerDevice(id.toInt());
	});
	connect(m_visualizer, &DropDown::activated, this, [](const QVariant & id) {
		Settings::setSoundVisualizerVisualizer(id.toInt());
	});
	connect(m_range, &RadioChoice::toggled, this, [this](bool on) {
		if (m_updating) return;
		Settings::setSoundVisualizerLiquidMode(!on);
		updateFromSettings();
	});
	connect(m_quietColor, &ColorDot::clicked, this, [this]() { pickColor(m_quietColor, false); });
	connect(m_loudColor, &ColorDot::clicked, this, [this]() { pickColor(m_loudColor, true); });
	connect(m_speed, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setSoundVisualizerLiquidSpeed(v);
	});

	updateFromSettings();
}

void SoundVizBody::showEvent(QShowEvent * event)
{
	ModeBody::showEvent(event);
	emit listsRequested(); // devices may have been plugged in or out
}

void SoundVizBody::pickColor(ColorDot * dot, bool isMax)
{
	auto apply = [isMax](const QColor & c) {
		if (isMax)
			Settings::setSoundVisualizerMaxColor(c);
		else
			Settings::setSoundVisualizerMinColor(c);
	};
	Settings::setSoundVisualizerLiquidMode(false);
	const QColor chosen = Panel::pickColor(this, dot->color(), apply);
	if (chosen.isValid())
		apply(chosen);
	updateFromSettings();
}

void SoundVizBody::setDevices(const QList<SoundManagerDeviceInfo> & devices, int recommended)
{
	m_recommendedDevice = recommended;
	QList<DropDown::Item> items;
	for (int i = 0; i < devices.size(); ++i) {
		if (i > 0 && devices[i].kind != devices[i - 1].kind)
			items << DropDown::Item{ QString(), QString(), QVariant(), false, true };
		DropDown::Item item{ devices[i].name, QString(), devices[i].id };
		item.enabled = devices[i].supported;
		items << item;
	}
	m_device->setItems(items);
	updateFromSettings();
}

void SoundVizBody::setVisualizers(const QList<SoundManagerVisualizerInfo> & visualizers, int recommended)
{
	m_recommendedVisualizer = recommended;
	QList<DropDown::Item> items;
	for (const SoundManagerVisualizerInfo & v : visualizers)
		items << DropDown::Item{ v.name, QString(), v.id };
	m_visualizer->setItems(items);
	updateFromSettings();
}

void SoundVizBody::updateFromSettings()
{
	m_updating = true;
	int device = Settings::getSoundVisualizerDevice();
	if (device == -1)
		device = m_recommendedDevice;
	m_device->setCurrentData(device);
	int visualizer = Settings::getSoundVisualizerVisualizer();
	if (visualizer == -1)
		visualizer = m_recommendedVisualizer;
	m_visualizer->setCurrentData(visualizer);

	const bool cycling = Settings::isSoundVisualizerLiquidMode();
	(cycling ? m_cycle : m_range)->setChecked(true);
	m_quietColor->setColor(Settings::getSoundVisualizerMinColor());
	m_loudColor->setColor(Settings::getSoundVisualizerMaxColor());
	m_speed->setValue(Settings::getSoundVisualizerLiquidSpeed());
	m_speed->setEnabled(cycling);

	// Only the Lightpack device smooths colors itself
	m_smoothnessHint->setVisible(Settings::getConnectedDevice() == SupportedDevices::DeviceTypeLightpack);
	m_updating = false;
}

#endif

}
