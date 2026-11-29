#pragma once

#include <QObject>
#include <QString>
#include <QMap>

struct libvlc_instance_t;
struct libvlc_media_player_t;
struct libvlc_event_t;

class PlayerCore : public QObject
{
    Q_OBJECT
public:
    explicit PlayerCore(QObject *parent = nullptr);
    ~PlayerCore() override;

    void playFile(const QString &filePath);
    void play();
    void pause();
    void stop();
    bool isPlaying() const;
    qint64 length() const;
    qint64 position() const;
    void setPosition(qint64 ms);
    void setVolume(int volume);
    int volume() const;

signals:
    void endReached();
    void errorOccurred(const QString &message);
    void playingChanged(bool playing);

public slots:
    qint64 parseDuration(const QString &filePath) const;
    QMap<QString, QString> parseMetadata(const QString &filePath) const;

private slots:
    void handleEndReached();
    void handleError();

private:
    static void onEndReached(const libvlc_event_t *event, void *userData);
    static void onError(const libvlc_event_t *event, void *userData);

    libvlc_instance_t *m_instance = nullptr;
    libvlc_media_player_t *m_player = nullptr;
};
