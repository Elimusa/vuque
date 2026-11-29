#include "AppStorage.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>

QString AppStorage::baseDir()
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!path.isEmpty()) {
        return path;
    }
    return QDir::homePath() + QStringLiteral("/AppData/Roaming/vuque");
}

QString AppStorage::cacheDir()
{
    return baseDir() + QStringLiteral("/cache");
}

QString AppStorage::configPath()
{
    return baseDir() + QStringLiteral("/config.json");
}

QString AppStorage::indexPath()
{
    return baseDir() + QStringLiteral("/library.json");
}

void AppStorage::ensureDirectories()
{
    QDir().mkpath(baseDir());
    QDir().mkpath(cacheDir());
}

bool AppStorage::loadConfig(QJsonObject &out)
{
    QFile file(configPath());
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isObject()) {
        return false;
    }
    out = doc.object();
    return true;
}

bool AppStorage::saveConfig(const QJsonObject &config)
{
    ensureDirectories();
    QFile file(configPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    file.write(QJsonDocument(config).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

bool AppStorage::loadLibrary(QList<Playlist> &playlists, QList<Track> &tracks, bool *migrated)
{
    if (migrated) *migrated = false;
    QFile file(indexPath());
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isObject()) {
        return false;
    }

    const QJsonObject root = doc.object();
    playlists.clear();
    tracks.clear();

    const QJsonArray trackArray = root.value(QStringLiteral("tracks")).toArray();
    for (const QJsonValue &value : trackArray) {
        tracks.append(trackFromJson(value.toObject()));
    }

    if (root.contains(QStringLiteral("playlists"))) {
        const QJsonArray playlistArray = root.value(QStringLiteral("playlists")).toArray();
        for (const QJsonValue &value : playlistArray) {
            const QJsonObject obj = value.toObject();
            Playlist playlist;
            playlist.id = obj.value(QStringLiteral("id")).toString();
            playlist.name = obj.value(QStringLiteral("name")).toString();
            const QJsonArray dirArray = obj.value(QStringLiteral("dirs")).toArray();
            for (const QJsonValue &dirValue : dirArray) {
                const QJsonObject dirObj = dirValue.toObject();
                playlist.dirs.append({dirObj.value(QStringLiteral("id")).toString(), dirObj.value(QStringLiteral("path")).toString()});
            }
            playlists.append(playlist);
        }
        return true;
    }

    // 旧版索引（扁平的 dirs）：并入一个默认播放列表，歌曲按原目录归属
    Playlist legacy;
    legacy.id = QStringLiteral("pl-default");
    legacy.name = QStringLiteral("我的音乐");
    const QJsonArray dirArray = root.value(QStringLiteral("dirs")).toArray();
    for (const QJsonValue &value : dirArray) {
        const QJsonObject obj = value.toObject();
        legacy.dirs.append({obj.value(QStringLiteral("id")).toString(), obj.value(QStringLiteral("path")).toString()});
    }
    if (legacy.dirs.isEmpty() && tracks.isEmpty()) {
        return true;
    }
    for (Track &track : tracks) {
        for (const MusicDir &dir : legacy.dirs) {
            if (dir.path == track.dirPath) {
                track.playlistId = legacy.id;
                track.dirId = dir.id;
                break;
            }
        }
    }
    playlists.append(legacy);
    if (migrated) *migrated = true;
    return true;
}

bool AppStorage::saveLibrary(const QList<Playlist> &playlists, const QList<Track> &tracks)
{
    ensureDirectories();
    QJsonObject root;
    root[QStringLiteral("version")] = 2;

    QJsonArray playlistArray;
    for (const Playlist &playlist : playlists) {
        QJsonObject obj;
        obj[QStringLiteral("id")] = playlist.id;
        obj[QStringLiteral("name")] = playlist.name;
        QJsonArray dirArray;
        for (const MusicDir &dir : playlist.dirs) {
            QJsonObject dirObj;
            dirObj[QStringLiteral("id")] = dir.id;
            dirObj[QStringLiteral("path")] = dir.path;
            dirArray.append(dirObj);
        }
        obj[QStringLiteral("dirs")] = dirArray;
        playlistArray.append(obj);
    }
    root[QStringLiteral("playlists")] = playlistArray;

    QJsonArray trackArray;
    for (const Track &track : tracks) {
        trackArray.append(trackToJson(track));
    }
    root[QStringLiteral("tracks")] = trackArray;

    QFile file(indexPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

QJsonObject AppStorage::trackToJson(const Track &track)
{
    QJsonObject obj;
    obj[QStringLiteral("id")] = track.id;
    obj[QStringLiteral("title")] = track.title;
    obj[QStringLiteral("filePath")] = track.filePath;
    obj[QStringLiteral("dirPath")] = track.dirPath;
    obj[QStringLiteral("playlistId")] = track.playlistId;
    obj[QStringLiteral("dirId")] = track.dirId;
    obj[QStringLiteral("format")] = track.format;
    obj[QStringLiteral("sampleRate")] = track.sampleRate;
    obj[QStringLiteral("added")] = track.added;
    obj[QStringLiteral("artist")] = track.artist;
    obj[QStringLiteral("album")] = track.album;
    obj[QStringLiteral("genre")] = track.genre;
    obj[QStringLiteral("year")] = track.year;
    obj[QStringLiteral("lyricsPath")] = track.lyricsPath;
    obj[QStringLiteral("durationMs")] = track.durationMs;
    obj[QStringLiteral("sizeMB")] = track.sizeMB;
    obj[QStringLiteral("hue")] = track.hue;
    return obj;
}

Track AppStorage::trackFromJson(const QJsonObject &obj)
{
    Track track;
    track.id = obj.value(QStringLiteral("id")).toString();
    track.title = obj.value(QStringLiteral("title")).toString();
    track.filePath = obj.value(QStringLiteral("filePath")).toString();
    track.dirPath = obj.value(QStringLiteral("dirPath")).toString();
    track.playlistId = obj.value(QStringLiteral("playlistId")).toString();
    track.dirId = obj.value(QStringLiteral("dirId")).toString();
    track.format = obj.value(QStringLiteral("format")).toString();
    track.sampleRate = obj.value(QStringLiteral("sampleRate")).toString();
    track.added = obj.value(QStringLiteral("added")).toString();
    track.artist = obj.value(QStringLiteral("artist")).toString();
    track.album = obj.value(QStringLiteral("album")).toString();
    track.genre = obj.value(QStringLiteral("genre")).toString();
    track.year = obj.value(QStringLiteral("year")).toString();
    track.lyricsPath = obj.value(QStringLiteral("lyricsPath")).toString();
    track.durationMs = static_cast<qint64>(obj.value(QStringLiteral("durationMs")).toInteger());
    track.sizeMB = obj.value(QStringLiteral("sizeMB")).toDouble();
    track.hue = obj.value(QStringLiteral("hue")).toInt();
    return track;
}
