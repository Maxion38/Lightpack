/*
 * AmbianceLibrary.cpp
 */

#include "AmbianceLibrary.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include "Settings.hpp"
#include "debug.h"

namespace Ambiance
{

namespace
{
	const char * const SeedResource = ":/ambiances/presets.json";

	// Text of the "_aide" line written in a new presets.json (the presets
	// themselves are in French, like the plugin they come from)
	const char * const HelpLine =
		u8"  \"_aide\": \"Ajoute/modifie librement. effect : static, gradient, breathe, aurora, ocean, candle, twinkle, "
		"orbit, rainbow, lava. speed = vitesse, scale = \u00e9talement, brightness = luminosit\u00e9 relative (0-1). "
		"playlist = presets jou\u00e9s \u00e0 tour de r\u00f4le (vide = tous). Prismatik relit ce fichier d\u00e8s qu'il est enregistr\u00e9.\",";
}

Library * Library::instance()
{
	static Library * library = new Library();
	return library;
}

Library::Library(QObject * parent)
	: QObject(parent), m_watcher(new QFileSystemWatcher(this))
{
	// Editors often save in several steps: wait until the file settles
	m_reloadTimer.setSingleShot(true);
	m_reloadTimer.setInterval(300);
	connect(&m_reloadTimer, &QTimer::timeout, this, &Library::reload);
	connect(m_watcher, &QFileSystemWatcher::fileChanged, &m_reloadTimer, qOverload<>(&QTimer::start));
	connect(m_watcher, &QFileSystemWatcher::directoryChanged, &m_reloadTimer, qOverload<>(&QTimer::start));

	ensureFileExists();
	reload();
}

QString Library::folderPath() const
{
	return SettingsScope::Settings::getApplicationDirPath() + QStringLiteral("Ambiances");
}

QString Library::filePath() const
{
	return folderPath() + QStringLiteral("/presets.json");
}

int Library::indexOf(const QString & name) const
{
	for (int i = 0; i < m_presets.size(); ++i)
		if (m_presets[i].name == name)
			return i;
	return -1;
}

QList<int> Library::playlist() const
{
	QList<int> list;
	for (const QString & name : m_playlistNames) {
		const int index = indexOf(name);
		if (index >= 0)
			list << index;
	}
	if (list.isEmpty())
		for (int i = 0; i < m_presets.size(); ++i)
			list << i;
	return list;
}

void Library::ensureFileExists()
{
	if (QFileInfo::exists(filePath()))
		return;
	QDir().mkpath(folderPath());

	// Start from the Ambiances plugin's own presets when it is installed, so
	// that presets edited there carry over; otherwise from the built-in copy.
	const QString pluginDir = SettingsScope::Settings::getApplicationDirPath() + QStringLiteral("Plugins/Ambiances/");
	QByteArray presets;
	QFile pluginPresets(pluginDir + QStringLiteral("presets.json"));
	if (pluginPresets.open(QIODevice::ReadOnly))
		presets = pluginPresets.readAll();
	QList<Preset> parsed;
	QStringList playlist;
	QString error;
	if (presets.isEmpty() || !load(presets, parsed, playlist, error)) {
		QFile seed(QString::fromLatin1(SeedResource));
		seed.open(QIODevice::ReadOnly);
		presets = seed.readAll();
	}

	// The plugin kept its playlist in config.json: bring it along
	QString playlistLine = QStringLiteral("  \"playlist\": [],");
	QFile config(pluginDir + QStringLiteral("config.json"));
	if (config.open(QIODevice::ReadOnly)) {
		const QJsonArray names = QJsonDocument::fromJson(config.readAll()).object().value(QStringLiteral("playlist")).toArray();
		if (!names.isEmpty())
			playlistLine = QStringLiteral("  \"playlist\": ")
				+ QString::fromUtf8(QJsonDocument(names).toJson(QJsonDocument::Compact)).replace(QStringLiteral("\",\""), QStringLiteral("\", \""))
				+ QLatin1Char(',');
	}

	// Edit the text rather than rewriting the JSON, to keep one preset per line
	QString text = QString::fromUtf8(presets);
	static const QRegularExpression helpLine(QStringLiteral("^[ \\t]*\"_aide\"[^\\n]*\\n"), QRegularExpression::MultilineOption);
	const QString header = QString::fromUtf8(HelpLine) + QLatin1Char('\n') + playlistLine + QLatin1Char('\n');
	if (text.contains(helpLine))
		text.replace(helpLine, header);
	else
		text.insert(text.indexOf(QLatin1Char('{')) + 1, QLatin1Char('\n') + header);

	QFile out(filePath());
	if (out.open(QIODevice::WriteOnly | QIODevice::Truncate))
		out.write(text.toUtf8());
	else
		qWarning() << Q_FUNC_INFO << "Cannot write" << filePath();
}

bool Library::load(const QByteArray & json, QList<Preset> & presets, QStringList & playlist, QString & error) const
{
	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
	if (document.isNull()) {
		// Give a line number: that is what one needs to fix a hand-edited file
		const int line = json.left(parseError.offset).count('\n') + 1;
		error = QStringLiteral("line %1: %2").arg(line).arg(parseError.errorString());
		return false;
	}
	const QJsonObject root = document.object();
	presets.clear();
	QStringList skipped;
	for (const QJsonValue & entry : root.value(QStringLiteral("presets")).toArray()) {
		Preset preset;
		QString reason;
		if (Preset::fromJson(entry.toObject(), preset, &reason))
			presets << preset;
		else
			skipped << QStringLiteral("%1 (%2)").arg(entry.toObject().value(QStringLiteral("name")).toString(QStringLiteral("?")), reason);
	}
	if (presets.isEmpty()) {
		error = QStringLiteral("no usable preset");
		return false;
	}
	playlist.clear();
	for (const QJsonValue & name : root.value(QStringLiteral("playlist")).toArray())
		playlist << name.toString();
	error = skipped.isEmpty() ? QString() : QStringLiteral("Left out: ") + skipped.join(QStringLiteral(", ")) + QLatin1Char('.');
	return true;
}

void Library::reload()
{
	QFile file(filePath());
	QByteArray json;
	if (file.open(QIODevice::ReadOnly))
		json = file.readAll();

	QList<Preset> presets;
	QStringList playlist;
	QString error;
	if (!json.isEmpty() && load(json, presets, playlist, error)) {
		m_presets = presets;
		m_playlistNames = playlist;
		m_lastError = error;
	} else {
		m_lastError = (json.isEmpty() ? QStringLiteral("the file cannot be read") : error)
			+ QStringLiteral(". The ambiances from before stay until it is fixed.");
		if (m_presets.isEmpty()) {
			// Nothing loaded yet: use the built-in presets until the file is fixed
			QFile seed(QString::fromLatin1(SeedResource));
			seed.open(QIODevice::ReadOnly);
			QString ignored;
			load(seed.readAll(), m_presets, m_playlistNames, ignored);
		}
	}
	if (!m_lastError.isEmpty())
		qWarning() << Q_FUNC_INFO << filePath() << m_lastError;
	watch();
	emit presetsChanged();
}

void Library::watch()
{
	// Saving by replacing the file drops the watch: add it again every time
	if (!m_watcher->files().isEmpty())
		m_watcher->removePaths(m_watcher->files());
	if (QFileInfo::exists(filePath()))
		m_watcher->addPath(filePath());
	if (m_watcher->directories().isEmpty() && QFileInfo::exists(folderPath()))
		m_watcher->addPath(folderPath());
}

}
