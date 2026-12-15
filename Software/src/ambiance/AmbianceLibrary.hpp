/*
 * AmbianceLibrary.hpp
 *
 * The ambiance presets, read from <Prismatik folder>/Ambiances/presets.json.
 * The file stays editable by hand: it is reloaded as soon as it is saved, and
 * a broken file keeps the previous presets until it is fixed.
 */

#pragma once

#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include "AmbianceEffects.hpp"

class QFileSystemWatcher;

namespace Ambiance
{

class Library : public QObject
{
	Q_OBJECT
public:
	static Library * instance();

	QString filePath() const;
	QString folderPath() const;
	const QList<Preset> & presets() const { return m_presets; }
	int indexOf(const QString & name) const;   // -1 if there is no such preset
	// Indexes of the presets the playlist goes through (all of them if the
	// file has no "playlist" list or none of its names match)
	QList<int> playlist() const;
	// Why the file could not be read the last time, empty if it was fine
	QString lastError() const { return m_lastError; }

public slots:
	void reload();

signals:
	void presetsChanged();

private:
	explicit Library(QObject * parent = nullptr);
	void ensureFileExists();
	void watch();
	bool load(const QByteArray & json, QList<Preset> & presets, QStringList & playlist, QString & error) const;

	QList<Preset> m_presets;
	QStringList m_playlistNames;
	QString m_lastError;
	QFileSystemWatcher * m_watcher;
	QTimer m_reloadTimer;
};

}
