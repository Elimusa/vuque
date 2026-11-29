#pragma once

#include <QDateTime>
#include <QMainWindow>
#include <QListWidgetItem>
#include <QPoint>
#include <QString>

#include "AppStorage.h"
#include "PlayerCore.h"

class CoverArt;
class EqualizerBar;
class GradientSlider;
class QAction;
class QActionGroup;
class QFrame;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QMenu;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QTimer;
class QToolButton;
class QVBoxLayout;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    void changeEvent(QEvent *event) override;

private slots:
    void showDetail();
    void showLyrics();
    void focusSearch();
    void createPlaylist();
    void addDirectory();
    void togglePlay();
    void playNext();
    void playPrevious();
    void onEndReached();
    void updatePosition();
    void onSeekStarted();
    void onSeekReleased();
    void onVolumeChanged(int value);
    void toggleMute();
    void toggleShuffle();
    void cycleRepeat();
    void onPlaylistClicked(QListWidgetItem *item);
    void onTableClicked(int row, int column);
    void onTableDoubleClicked(int row, int column);
    void onSearchChanged(const QString &text);
    void toggleDetail();
    void showList();
    void showLyricsMgr();
    void changePage(int page);
    void uploadLyrics();
    void showToast(const QString &message);
    void onSystemSchemeChanged();

private:
    enum class RepeatMode { All, One, Off };
    enum class UiViewMode { ListView, DetailView, LyricsView, LyricsMgrView };
    enum ContentPage { ListPage = 0, DetailPage = 1, LyricsPage = 2, LyricsMgrPage = 3 };

    struct LyricsEntry {
        QString path;
        QString songTitle;
        bool linked = false;
        QDateTime added;
    };

    void buildUi();
    void applyStyle();
    void updateColumnWidths();
    void updateStatusBadgeWidth();
    bool updatePageSize();
    void loadLibrary();
    void loadThemeConfig(const QJsonObject &config);
    void saveConfig();
    bool saveIndex();
    void playTrack(int index);
    // 选中（不播放）：只切换列表高亮，正在播放的音乐与播放器面板保持不变
    void selectTrack(int index);
    void refreshPlaylists();
    void refreshTable();
    void refreshPlayer();
    void refreshDetail();
    void refreshLyricsStage();
    QList<LyricsEntry> collectLyricsEntries() const;
    void refreshLyricsMgr();
    void removeLyricsEntry(const QString &path);
    void updateLyricsColumnWidths();
    void refreshPages(int totalPages);
    void updateLyrics();
    void updatePlayIcon();
    void refreshTransportButtons();
    void updateViewTitle();
    void applyTheme();
    void refreshThemeIcons();
    void syncTopArea();
    void setDetailToggle(bool on);
    void toggleMaximize();
    void buildThemeMenu();
    void syncThemeMenu();
    QString formatTime(qint64 ms) const;
    static bool isAudioFile(const QString &path);
    static QColor hueColor(int hue, int lightness = 62);
    QList<int> visibleIndexes() const;

    Playlist *playlistById(const QString &id);
    int countInPlaylist(const QString &id) const;
    QString askPlaylistName(const QString &currentName = QString());
    bool confirmRemoval(const QString &title, const QString &message);
    int scanDirectory(const QString &playlistId, const QString &dirId, const QString &path);
    void addDirectoryToPlaylist(const QString &playlistId, const QString &path);
    void renamePlaylist(const QString &id);
    void removePlaylist(const QString &id);
    void removeDirectory(const QString &playlistId, const QString &dirId);
    // 从曲库删除歌曲后校正当前曲目：被删的正是当前曲目时停止播放
    void fixCurrentAfterRemoval(const QString &currentTrackId);
    void fixSelectionAfterRemoval(const QString &currentTrackId);

    PlayerCore *m_player = nullptr;
    QTimer *m_timer = nullptr;

    QWidget *m_titleBar = nullptr;
    QToolButton *m_minimizeBtn = nullptr;
    QToolButton *m_maximizeBtn = nullptr;
    QToolButton *m_closeBtn = nullptr;
    bool m_titleDragging = false;
    QPoint m_titleDragPos;

    QWidget *m_shell = nullptr;
    QWidget *m_topbar = nullptr;
    QWidget *m_contextBar = nullptr;
    QLabel *m_contextCrumb = nullptr;
    QPushButton *m_lyricsModeBtn = nullptr;
    QPushButton *m_backDetailBtn = nullptr;
    QListWidget *m_plList = nullptr;
    QLabel *m_plCountBadge = nullptr;
    QLineEdit *m_search = nullptr;
    QWidget *m_searchBox = nullptr;
    QLabel *m_searchIcon = nullptr;
    QPushButton *m_detailBtn = nullptr;
    QLabel *m_viewTitle = nullptr;
    QLabel *m_trackChip = nullptr;
    QPushButton *m_addBtn = nullptr;
    QLabel *m_emptyIcon = nullptr;
    QLabel *m_emptyTitle = nullptr;
    QLabel *m_emptyHint = nullptr;
    QPushButton *m_clearBtn = nullptr;
    QPushButton *m_backBtn = nullptr;
    QPushButton *m_uploadLyricsBtn = nullptr;
    QToolButton *m_lyricsMgrBtn = nullptr;
    QToolButton *m_settingsBtn = nullptr;
    QMenu *m_themeMenu = nullptr;
    QAction *m_themeSectionAction = nullptr;
    QActionGroup *m_themeActionGroup = nullptr;
    QList<QAction *> m_modeActions;
    QList<QAction *> m_themeActions;

    CoverArt *m_npArt = nullptr;
    CoverArt *m_detailArt = nullptr;
    QLabel *m_npTitle = nullptr;
    QLabel *m_npDir = nullptr;
    QLabel *m_npFormat = nullptr;
    QLabel *m_npState = nullptr;
    QToolButton *m_shuffleBtn = nullptr;
    QToolButton *m_prevBtn = nullptr;
    QToolButton *m_playBtn = nullptr;
    QToolButton *m_nextBtn = nullptr;
    QToolButton *m_repeatBtn = nullptr;
    QToolButton *m_muteBtn = nullptr;
    GradientSlider *m_seek = nullptr;
    GradientSlider *m_volume = nullptr;
    QLabel *m_timeCurrent = nullptr;
    QLabel *m_timeTotal = nullptr;

    QStackedWidget *m_content = nullptr;
    QTableWidget *m_table = nullptr;
    QWidget *m_emptyState = nullptr;
    QWidget *m_pager = nullptr;
    QLabel *m_pagerInfo = nullptr;
    QHBoxLayout *m_pagesLayout = nullptr;
    QLabel *m_detailTitle = nullptr;
    QLabel *m_detailFile = nullptr;
    QWidget *m_detailChips = nullptr;
    QWidget *m_detailMeta = nullptr;
    QWidget *m_detailFacts = nullptr;
    QWidget *m_detailBody = nullptr;
    QWidget *m_detailSide = nullptr;
    QListWidget *m_lyrics = nullptr;
    QWidget *m_lyricsView = nullptr;
    QFrame *m_lyricsStage = nullptr;
    QListWidget *m_lyricsStageLines = nullptr;
    QWidget *m_lyricsMgrView = nullptr;
    QTableWidget *m_lyricsTable = nullptr;
    QWidget *m_lyricsMgrEmpty = nullptr;
    QLabel *m_lyricsMgrEmptyIcon = nullptr;

    QWidget *m_toast = nullptr;
    QLabel *m_toastIcon = nullptr;
    QLabel *m_toastText = nullptr;
    QLabel *m_toastCountdown = nullptr;
    QToolButton *m_toastClose = nullptr;
    QTimer *m_toastTimer = nullptr;
    int m_toastSeconds = 0;
    bool m_toastPaused = false;

    QList<Track> m_tracks;
    QList<Playlist> m_playlists;
    QList<LyricsEntry> m_lyricsEntries;
    QString m_query;
    QString m_plFilter; // 为空表示“全部歌曲”
    UiViewMode m_viewMode = UiViewMode::ListView;
    int m_page = 1;
    int m_pageSize = 12;
    int m_currentIndex = -1;
    // 列表中用户选中的曲目（只影响高亮，不打断正在播放的音乐）
    int m_selectedIndex = -1;
    // 表格中鼠标悬停的行（-1 表示没有），用于行首播放按钮
    int m_hoverRow = -1;
    // 当前已载入播放器的文件路径（用于区分“暂停续播”与“重新播放”）
    QString m_loadedPath;
    bool m_seeking = false;
    bool m_playing = false;
    bool m_shuffle = false;
    RepeatMode m_repeat = RepeatMode::All;
    int m_volumeValue = 70;
    int m_lastVolume = 70;
    qint64 m_demoPosition = 0;
};
