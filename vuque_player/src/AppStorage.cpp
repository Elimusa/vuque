#include "AppStorage.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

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

QString AppStorage::lyricsDir()
{
    return baseDir() + QStringLiteral("/lyrics");
}

void AppStorage::ensureDirectories()
{
    QDir().mkpath(baseDir());
    QDir().mkpath(cacheDir());
    QDir().mkpath(lyricsDir());
}

namespace {

// 库内文件名使用“曲目名-短哈希.扩展名”，先清洗非法字符，避免中文/特殊字符导致写入失败。
QString safeLyricsFileName(const QString &rawTitle, int maxLength)
{
    QString name;
    for (const QChar &ch : rawTitle) {
        const ushort code = ch.unicode();
        const bool illegal = ch == QLatin1Char('/') || ch == QLatin1Char('\\') ||
                             ch == QLatin1Char(':') || ch == QLatin1Char('*') ||
                             ch == QLatin1Char('?') || ch == QLatin1Char('"') ||
                             ch == QLatin1Char('<') || ch == QLatin1Char('>') ||
                             ch == QLatin1Char('|') || code < 32;
        name.append(illegal ? QLatin1Char('_') : ch);
    }
    name = name.trimmed();
    if (name.size() > maxLength) {
        name = name.left(maxLength);
    }
    while (!name.isEmpty() && (name.endsWith(QLatin1Char('.')) || name.endsWith(QLatin1Char(' ')))) {
        name.chop(1);
    }
    return name.isEmpty() ? QStringLiteral("未命名歌曲") : name;
}

Qt::CaseSensitivity pathCaseSensitivity()
{
#ifdef Q_OS_WIN
    return Qt::CaseInsensitive;
#else
    return Qt::CaseSensitive;
#endif
}

} // namespace

bool AppStorage::isLyricsInLibrary(const QString &path)
{
    if (path.isEmpty() || !QDir::isAbsolutePath(path)) {
        return false;
    }
    const QString root = QDir::cleanPath(QDir(lyricsDir()).absoluteFilePath(QStringLiteral(".")));
    const QString target = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    const QString prefix = root + QLatin1Char('/');
    if (target.size() <= prefix.size() || !target.startsWith(prefix, pathCaseSensitivity())) {
        return false;
    }
    // 只接受歌词库根目录下的直接文件，拒绝子目录与目录本身。
    return !target.mid(prefix.size()).contains(QLatin1Char('/'));
}

bool AppStorage::copyLyricsIntoLibrary(const QString &sourcePath, const QString &trackTitle,
                                       QString *outPath, QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error) *error = message;
        return false;
    };

    const QFileInfo sourceInfo(sourcePath);
    if (!sourceInfo.exists() || !sourceInfo.isFile()) {
        return fail(QStringLiteral("歌词文件不存在"));
    }
    if (!sourceInfo.isReadable()) {
        return fail(QStringLiteral("歌词文件不可读"));
    }
    QFile source(sourcePath);
    if (!source.open(QIODevice::ReadOnly)) {
        return fail(QStringLiteral("无法读取歌词文件"));
    }
    const QByteArray content = source.readAll();
    source.close();
    if (QString::fromUtf8(content).trimmed().isEmpty()) {
        return fail(QStringLiteral("歌词文件内容为空"));
    }

    QString suffix = sourceInfo.suffix().toLower();
    if (suffix != QStringLiteral("lrc") && suffix != QStringLiteral("txt")) {
        suffix = QStringLiteral("lrc");
    }
    // 内容 + 时间戳 + UUID 参与短哈希：不同曲目、同一曲目多次上传都得到独立文件。
    const QByteArray seed = content + QByteArray::number(QDateTime::currentMSecsSinceEpoch()) +
                            QUuid::createUuid().toByteArray();
    const QString hash = QCryptographicHash::hash(seed, QCryptographicHash::Sha1).toHex().left(8);
    const QString fileName = QStringLiteral("%1-%2.%3")
                                 .arg(safeLyricsFileName(trackTitle, 60), hash, suffix);
    const QString finalPath = QDir(lyricsDir()).absoluteFilePath(fileName);

    ensureDirectories();
    QSaveFile dest(finalPath);
    if (!dest.open(QIODevice::WriteOnly)) {
        return fail(QStringLiteral("无法写入歌词库"));
    }
    dest.write(content);
    if (!dest.commit()) {
        return fail(QStringLiteral("歌词写入歌词库失败"));
    }
    if (outPath) {
        *outPath = finalPath;
    }
    return true;
}

bool AppStorage::removeLyricsFromLibrary(const QString &path, QString *error)
{
    if (!isLyricsInLibrary(path)) {
        if (error) *error = QStringLiteral("不是歌词库内的文件");
        return false;
    }
    const QFileInfo info(path);
    if (!info.exists()) {
        return true;
    }
    if (!QFile::remove(path)) {
        if (error) *error = QStringLiteral("无法删除歌词库文件");
        return false;
    }
    return true;
}

QStringList AppStorage::libraryLyricsFiles()
{
    ensureDirectories();
    QStringList files;
    const QFileInfoList infos = QDir(lyricsDir()).entryInfoList(
        {QStringLiteral("*.lrc"), QStringLiteral("*.txt")}, QDir::Files, QDir::Name);
    for (const QFileInfo &info : infos) {
        files << info.absoluteFilePath();
    }
    return files;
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
