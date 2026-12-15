/*
 * AmbianceBody.cpp
 */

#include "AmbianceBody.hpp"

#include <QDesktopServices>
#include <QEnterEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QUrl>

#include "Settings.hpp"
#include "ambiance/AmbianceLibrary.hpp"
#include "ambiance/AmbianceManager.hpp"

using namespace SettingsScope;

namespace Panel
{
using namespace PanelTheme;

namespace
{
	constexpr int PreviewCells = 32;     // like the plugin's panel
	constexpr int AnimationFps = 12;
	constexpr int CardHeight = 70;
	constexpr int CardRadius = 10;
	const int PlaylistChoices[] = { 5, 10, 15, 30, 60, 120 };
}

// -------------------------------------------------------------- AmbianceCard

AmbianceCard::AmbianceCard(const Ambiance::Preset & preset, QWidget * parent)
	: QAbstractButton(parent), m_preset(preset)
{
	setCheckable(true);
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
	setFixedHeight(CardHeight);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	setToolTip(preset.name);
}

QSize AmbianceCard::sizeHint() const
{
	return QSize(170, CardHeight);
}

void AmbianceCard::setPreview(const QVector<QColor> & colors)
{
	m_preview = colors;
	update();
}

void AmbianceCard::enterEvent(QEnterEvent * event)
{
	m_hovered = true;
	update();
	QAbstractButton::enterEvent(event);
}

void AmbianceCard::leaveEvent(QEvent * event)
{
	m_hovered = false;
	update();
	QAbstractButton::leaveEvent(event);
}

void AmbianceCard::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QRectF card = QRectF(rect()).adjusted(1, 1, -1, -1);
	p.setPen(isChecked() ? QPen(knob(), 1.6) : QPen(m_hovered ? QColor(0x4a, 0x4a, 0x4a) : QColor(0x33, 0x33, 0x33), 1));
	p.setBrush(m_hovered ? controlHover() : control());
	p.drawRoundedRect(card, CardRadius, CardRadius);

	// Animated strip
	const QRectF strip(card.left() + 8, card.top() + 8, card.width() - 16, 20);
	QPainterPath clip;
	clip.addRoundedRect(strip, 5, 5);
	p.save();
	p.setClipPath(clip);
	p.setPen(Qt::NoPen);
	if (m_preview.isEmpty()) {
		p.fillRect(strip, QColor(0x1a, 0x1a, 0x1a));
	} else {
		const double cell = strip.width() / m_preview.size();
		for (int i = 0; i < m_preview.size(); ++i)
			p.fillRect(QRectF(strip.left() + i * cell, strip.top(), cell + 0.6, strip.height()), m_preview[i]);
	}
	p.restore();

	// Name, then the tags in grey
	const int x = int(strip.left()) + 1;
	const int width = int(strip.width()) - 2;
	QFont nameFont = font();
	nameFont.setWeight(QFont::DemiBold);
	nameFont.setPointSizeF(font().pointSizeF() - 0.5);
	QFont tagFont = font();
	tagFont.setPointSizeF(font().pointSizeF() - 1.5);
	const QFontMetrics nameMetrics(nameFont);
	const QFontMetrics tagMetrics(tagFont);
	int y = int(strip.bottom()) + 4;
	p.setFont(nameFont);
	p.setPen(PanelTheme::text());
	p.drawText(QRect(x, y, width, nameMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
			   nameMetrics.elidedText(m_preset.name, Qt::ElideRight, width));
	y += nameMetrics.height() - 1;
	p.setFont(tagFont);
	p.setPen(textSecondary());
	p.drawText(QRect(x, y, width, tagMetrics.height()), Qt::AlignLeft | Qt::AlignVCenter,
			   tagMetrics.elidedText(m_preset.tags.join(QStringLiteral(" · ")), Qt::ElideRight, width));
}

// -------------------------------------------------------------- AmbianceBody

AmbianceBody::AmbianceBody(QWidget * parent)
	: ModeBody(parent)
{
	QVBoxLayout * layout = contentLayout();

	addSection(layout, tr("General"), true);
	m_intensity = new SliderRow(tr("Intensity"), Profile::Ambiance::IntensityMin, Profile::Ambiance::IntensityMax, this);
	m_intensity->setValueFormatter([](int v) { return QStringLiteral("%1%").arg(v); });
	layout->addWidget(m_intensity);

	addSection(layout, tr("Ambiances"));
	m_fileError = makeHint(QString(), this);
	m_fileError->setStyleSheet(QStringLiteral("color: #f0a37a;"));
	m_fileError->setVisible(false);
	layout->addWidget(m_fileError);
	m_grid = new QGridLayout();
	m_grid->setContentsMargins(0, 0, 0, 0);
	m_grid->setHorizontalSpacing(10);
	m_grid->setVerticalSpacing(10);
	layout->addLayout(m_grid);

	addSection(layout, tr("Playlist"));
	auto * playlistRow = new QHBoxLayout();
	playlistRow->setSpacing(10);
	m_playlist = new ToggleSwitch(tr("Change ambiance every"), this);
	m_playlistMinutes = new DropDown(this);
	m_playlistMinutes->setFixedWidth(100);
	playlistRow->addWidget(m_playlist);
	playlistRow->addStretch(1);
	playlistRow->addWidget(m_playlistMinutes);
	layout->addLayout(playlistRow);
	m_playlistHint = makeHint(QString(), this);
	layout->addWidget(m_playlistHint);

	QVBoxLayout * more = addMoreOptions();
	auto * openFile = new LinkButton(tr("Open the presets file"), this);
	openFile->setFixedSize(openFile->sizeHint());
	more->addWidget(openFile, 0, Qt::AlignLeft);
	more->addWidget(makeHint(tr("Add or change ambiances in this file: one line per ambiance, with its effect, colors and speed. "
								"Prismatik reads it again as soon as you save it."), this));
	layout->addStretch(1);

	connect(m_intensity, &SliderRow::valueChanged, this, [this](int v) {
		if (!m_updating) Settings::setAmbianceIntensity(v);
	});
	connect(m_playlist, &ToggleSwitch::toggled, this, [this](bool on) {
		if (!m_updating) Settings::setAmbiancePlaylistEnabled(on);
	});
	connect(m_playlistMinutes, &DropDown::activated, this, [](const QVariant & minutes) {
		Settings::setAmbiancePlaylistMinutes(minutes.toInt());
	});
	connect(openFile, &LinkButton::clicked, this, []() {
		QDesktopServices::openUrl(QUrl::fromLocalFile(Ambiance::Library::instance()->filePath()));
	});
	connect(Ambiance::Library::instance(), &Ambiance::Library::presetsChanged, this, &AmbianceBody::rebuildCards);

	const Settings * settings = Settings::settingsSingleton();
	connect(settings, &Settings::ambiancePresetChanged, this, &AmbianceBody::updateFromSettings);
	connect(settings, &Settings::ambianceIntensityChanged, this, &AmbianceBody::updateFromSettings);
	connect(settings, &Settings::ambiancePlaylistEnabledChanged, this, &AmbianceBody::updateFromSettings);
	connect(settings, &Settings::ambiancePlaylistMinutesChanged, this, &AmbianceBody::updateFromSettings);

	m_animation.setInterval(1000 / AnimationFps);
	connect(&m_animation, &QTimer::timeout, this, &AmbianceBody::animate);
	m_clock.start();

	rebuildCards();
}

void AmbianceBody::rebuildCards()
{
	for (AmbianceCard * card : std::as_const(m_cards)) {
		m_grid->removeWidget(card);
		card->deleteLater();
	}
	m_cards.clear();

	const Ambiance::Library * library = Ambiance::Library::instance();
	const QList<Ambiance::Preset> & presets = library->presets();
	for (int i = 0; i < presets.size(); ++i) {
		auto * card = new AmbianceCard(presets[i], this);
		connect(card, &AmbianceCard::clicked, this, [card]() {
			Settings::setAmbiancePreset(card->preset().name);
		});
		m_grid->addWidget(card, i / 2, i % 2);
		m_cards << card;
	}

	const QString error = library->lastError();
	m_fileError->setText(tr("Problem in presets.json: %1").arg(error));
	m_fileError->setVisible(!error.isEmpty());
	animate();
	updateFromSettings();
}

void AmbianceBody::animate()
{
	const double t = m_clock.elapsed() / 1000.0;
	for (AmbianceCard * card : std::as_const(m_cards)) {
		const QVector<Ambiance::Rgb> frame = Ambiance::render(PreviewCells, t, card->preset());
		QVector<QColor> colors;
		colors.reserve(frame.size());
		for (const QRgb rgb : AmbianceManager::toColors(frame, 1.0))
			colors << QColor(rgb);
		card->setPreview(colors);
	}
}

void AmbianceBody::showEvent(QShowEvent * event)
{
	ModeBody::showEvent(event);
	m_animation.start();
}

void AmbianceBody::hideEvent(QHideEvent * event)
{
	m_animation.stop();
	ModeBody::hideEvent(event);
}

void AmbianceBody::updateFromSettings()
{
	m_updating = true;
	m_intensity->setValue(Settings::getAmbianceIntensity());

	// The current preset, or the first one when the name is unknown (as played)
	const Ambiance::Library * library = Ambiance::Library::instance();
	const int current = qMax(0, library->indexOf(Settings::getAmbiancePreset()));
	for (int i = 0; i < m_cards.size(); ++i)
		m_cards[i]->setChecked(i == current);

	m_playlist->setChecked(Settings::isAmbiancePlaylistEnabled());
	const int minutes = Settings::getAmbiancePlaylistMinutes();
	QList<DropDown::Item> items;
	bool listed = false;
	for (int choice : PlaylistChoices) {
		items << DropDown::Item{ tr("%1 min").arg(choice), QString(), choice };
		listed = listed || choice == minutes;
	}
	if (!listed) // a value set in the profile by hand
		items << DropDown::Item{ tr("%1 min").arg(minutes), QString(), minutes };
	m_playlistMinutes->setItems(items);
	m_playlistMinutes->setCurrentData(minutes);
	m_playlistMinutes->setEnabled(m_playlist->isChecked());

	const QList<int> playlist = library->playlist();
	m_playlistHint->setText(playlist.size() == library->presets().size()
		? tr("Goes through all the ambiances, fading slowly from one to the next.")
		: tr("Goes through the %n ambiances of the playlist in presets.json, fading slowly from one to the next.", nullptr, playlist.size()));
	m_updating = false;
}

}
