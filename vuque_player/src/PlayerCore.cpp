#include "PlayerCore.h"

#include <vlc/libvlc.h>
#include <vlc/libvlc_media.h>
#include <vlc/libvlc_media_player.h>

#include <QFileInfo>
#include <QMetaObject>
#include <QUrl>
#include <QtGlobal>

namespace {
libvlc_media_t *createMedia(libvlc_instance_t *instance, const QString &filePath)
{
    const QString absolute = QFileInfo(filePath).absoluteFilePath();
    const QByteArray uri = QUrl::fromLocalFile(absolute).toString(QUrl::FullyEncoded).toUtf8();
    return libvlc_media_new_location(instance, uri.constData());
}
} // namespace

PlayerCore::PlayerCore(QObject *parent)
    : QObject(parent)
{
    m_instance = libvlc_new(0, nullptr);
}

PlayerCore::~PlayerCore()
{
    stop();
    if (m_instance) {
        libvlc_release(m_instance);
        m_instance = nullptr;
    }
}

void PlayerCore::playFile(const QString &filePath)
{
    stop();
    if (!m_instance) {
        return;
    }

    libvlc_media_t *media = createMedia(m_instance, filePath);
    if (!media) {
        emit errorOccurred(QStringLiteral("无法打开音频文件：%1").arg(filePath));
        return;
    }

    m_player = libvlc_media_player_new_from_media(media);
    libvlc_media_release(media);
    if (!m_player) {
        return;
    }

    libvlc_event_manager_t *manager = libvlc_media_player_event_manager(m_player);
    if (manager) {
        libvlc_event_attach(manager, libvlc_MediaPlayerEndReached, onEndReached, this);
        libvlc_event_attach(manager, libvlc_MediaPlayerEncounteredError, onError, this);
    }

    libvlc_media_player_play(m_player);
}

qint64 PlayerCore::parseDuration(const QString &filePath) const
{
    if (!m_instance) {
        return 0;
    }
    libvlc_media_t *media = createMedia(m_instance, filePath);
    if (!media) {
        return 0;
    }
    libvlc_media_parse_with_options(media, libvlc_media_parse_local, 3000);
    const qint64 duration = static_cast<qint64>(libvlc_media_get_duration(media));
    libvlc_media_release(media);
    return duration > 0 ? duration : 0;
}

QMap<QString, QString> PlayerCore::parseMetadata(const QString &filePath) const
{
    QMap<QString, QString> result;
    if (!m_instance) {
        return result;
    }
    libvlc_media_t *media = createMedia(m_instance, filePath);
    if (!media) {
        return result;
    }
    libvlc_media_parse_with_options(media, libvlc_media_parse_local, 3000);

    struct MetaField {
        libvlc_meta_t key;
        const char *name;
    };
    static const MetaField fields[] = {
        {libvlc_meta_Title, "title"},
        {libvlc_meta_Artist, "artist"},
        {libvlc_meta_Album, "album"},
        {libvlc_meta_Genre, "genre"},
        {libvlc_meta_Date, "date"},
        {libvlc_meta_AlbumArtist, "albumArtist"},
        {libvlc_meta_TrackNumber, "trackNumber"},
        {libvlc_meta_Description, "description"},
        {libvlc_meta_Copyright, "copyright"},
        {libvlc_meta_Language, "language"}
    };
    for (const MetaField &field : fields) {
        char *value = libvlc_media_get_meta(media, field.key);
        if (value && *value) {
            result[QString::fromLatin1(field.name)] = QString::fromUtf8(value);
        }
        if (value) {
            libvlc_free(value);
        }
    }
    libvlc_media_release(media);
    return result;
}

void PlayerCore::play()
{
    if (m_player) {
        libvlc_media_player_play(m_player);
    }
}

void PlayerCore::pause()
{
    if (m_player && libvlc_media_player_is_playing(m_player)) {
        libvlc_media_player_pause(m_player);
    }
}

void PlayerCore::stop()
{
    if (!m_player) {
        return;
    }

    libvlc_event_manager_t *manager = libvlc_media_player_event_manager(m_player);
    if (manager) {
        libvlc_event_detach(manager, libvlc_MediaPlayerEndReached, onEndReached, this);
        libvlc_event_detach(manager, libvlc_MediaPlayerEncounteredError, onError, this);
    }
    libvlc_media_player_stop(m_player);
    libvlc_media_player_release(m_player);
    m_player = nullptr;
}

bool PlayerCore::isPlaying() const
{
    return m_player && libvlc_media_player_is_playing(m_player);
}

qint64 PlayerCore::length() const
{
    if (!m_player) {
        return 0;
    }
    const qint64 value = static_cast<qint64>(libvlc_media_player_get_length(m_player));
    return value > 0 ? value : 0;
}

qint64 PlayerCore::position() const
{
    if (!m_player) {
        return 0;
    }
    const qint64 value = static_cast<qint64>(libvlc_media_player_get_time(m_player));
    return value > 0 ? value : 0;
}

void PlayerCore::setPosition(qint64 ms)
{
    if (m_player && ms >= 0) {
        libvlc_media_player_set_time(m_player, ms);
    }
}

void PlayerCore::setVolume(int volume)
{
    if (m_player) {
        libvlc_audio_set_volume(m_player, qBound(0, volume, 100));
    }
}

int PlayerCore::volume() const
{
    return m_player ? libvlc_audio_get_volume(m_player) : 100;
}

void PlayerCore::onEndReached(const libvlc_event_t *, void *userData)
{
    PlayerCore *self = static_cast<PlayerCore *>(userData);
    QMetaObject::invokeMethod(self, "handleEndReached", Qt::QueuedConnection);
}

void PlayerCore::onError(const libvlc_event_t *, void *userData)
{
    PlayerCore *self = static_cast<PlayerCore *>(userData);
    QMetaObject::invokeMethod(self, "handleError", Qt::QueuedConnection);
}

void PlayerCore::handleEndReached()
{
    emit endReached();
}

void PlayerCore::handleError()
{
    emit errorOccurred(QStringLiteral("无法播放该音频文件，可能是格式不支持或文件已损坏。"));
}
