#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <QMetaType>

struct Track {
    QString id;
    QString title;
    QString filePath;
    QString dirPath;
    QString playlistId;
    QString dirId;
    QString format;
    QString sampleRate;
    QString added;
    QString artist;
    QString album;
    QString genre;
    QString year;
    QString lyricsPath;
    qint64 durationMs = 0;
    double sizeMB = 0;
    int hue = 0;
};
Q_DECLARE_METATYPE(Track)

struct MusicDir {
    QString id;
    QString path;
};

// 播放列表聚合若干目录；目录中的音频文件递归索引后归属到该播放列表
struct Playlist {
    QString id;
    QString name;
    QList<MusicDir> dirs;
};

class AppStorage
{
public:
    static QString baseDir();
    static QString cacheDir();
    static QString configPath();
    static QString indexPath();
    static QString lyricsDir();

    static void ensureDirectories();

    // 歌词库操作：复制进库 / 删除库内文件 / 扫描库内文件。
    // 复制与删除失败时通过 error 返回可展示给用户的原因。
    static bool copyLyricsIntoLibrary(const QString &sourcePath, const QString &trackTitle,
                                      QString *outPath, QString *error = nullptr);
    static bool removeLyricsFromLibrary(const QString &path, QString *error = nullptr);
    static bool isLyricsInLibrary(const QString &path);
    static QStringList libraryLyricsFiles();

    static bool loadConfig(QJsonObject &out);
    static bool saveConfig(const QJsonObject &config);

    // migrated 非空时回写是否由旧版（扁平 dirs）索引迁移而来
    static bool loadLibrary(QList<Playlist> &playlists, QList<Track> &tracks, bool *migrated = nullptr);
    static bool saveLibrary(const QList<Playlist> &playlists, const QList<Track> &tracks);

private:
    static QJsonObject trackToJson(const Track &track);
    static Track trackFromJson(const QJsonObject &obj);
};
