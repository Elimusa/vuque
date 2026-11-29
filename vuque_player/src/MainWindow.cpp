#include "MainWindow.h"

#include "CustomWidgets.h"
#include "Icons.h"
#include "Theme.h"
#include "platform/Platform.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCursor>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonObject>
#include <QGuiApplication>
#include <QGraphicsDropShadowEffect>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollBar>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QStyle>
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#include <QStyleHints>
#endif
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTime>
#include <QTimer>
#include <QToolButton>
#include <QUuid>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <functional>

QString formatMs(qint64 ms)
{
    const qint64 sec = qMax<qint64>(0, ms / 1000);
    return QStringLiteral("%1:%2").arg(sec / 60, 2, 10, QLatin1Char('0')).arg(sec % 60, 2, 10, QLatin1Char('0'));
}

void setElidedText(QLabel *label, const QString &text, int fallbackWidth, Qt::TextElideMode mode)
{
    if (!label) return;
    const int width = label->width() > 0 ? label->width() : fallbackWidth;
    QFontMetrics fm(label->font());
    label->setText(fm.elidedText(text, mode, width));
}

namespace {

const char *kAudioFilters = "*.mp3 *.wav *.flac *.ogg *.oga *.m4a *.aac *.wma *.ape *.opus *.aiff *.alac *.mp4 *.mkv";

// 曲目列表行高（像素）
const int kRowHeight = 44;

QString newId(const char *prefix)
{
    return QString::fromLatin1(prefix) + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

struct LyricLine {
    qint64 timeMs = 0;
    QString text;
};

// 解析 [mm:ss.xx] / [mm:ss:xx]，返回毫秒；元数据标签返回 false。
bool parseLrcTimeTag(const QString &tag, qint64 *outMs)
{
    const QStringList parts = tag.split(QLatin1Char(':'));
    if (parts.size() < 2 || parts.size() > 3) return false;

    QString seconds = parts.last();
    QString fraction;
    if (parts.size() == 3) {
        // [mm:ss:xx] 中第三段是百分秒，不是小时。
        fraction = seconds;
        seconds = parts.at(1);
    } else {
        const int dot = seconds.indexOf(QLatin1Char('.'));
        if (dot >= 0) {
            fraction = seconds.mid(dot + 1);
            seconds = seconds.left(dot);
        }
    }

    bool ok = false;
    const int minutes = parts.first().toInt(&ok);
    if (!ok || minutes < 0) return false;
    const int secs = seconds.toInt(&ok);
    if (!ok || secs < 0 || secs > 59) return false;

    qint64 ms = (qint64(minutes) * 60 + secs) * 1000;
    if (!fraction.isEmpty()) {
        const int value = fraction.toInt(&ok);
        if (!ok || value < 0) return false;
        if (fraction.size() == 1) {
            ms += value * 100;
        } else if (fraction.size() == 2) {
            ms += value * 10;
        } else {
            ms += value;
        }
    }
    *outMs = ms;
    return true;
}

// 优先使用 LRC 时间标签；没有时间标签的纯文本才退化成按曲目时长均分。
QList<LyricLine> parseLyrics(const Track &t)
{
    QList<LyricLine> tagged;
    QStringList plain;
    if (t.lyricsPath.isEmpty() || !QFileInfo(t.lyricsPath).exists()) {
        return tagged;
    }
    QFile file(t.lyricsPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return tagged;
    }
    const QString content = QString::fromUtf8(file.readAll());
    file.close();

    qint64 offsetMs = 0;
    for (const QString &raw : content.split('\n')) {
        QString line = raw.trimmed();
        if (line.isEmpty()) continue;
        QList<qint64> times;
        while (line.startsWith(QLatin1Char('['))) {
            const int close = line.indexOf(QLatin1Char(']'));
            if (close < 0) break;
            const QString tag = line.mid(1, close - 1).trimmed();
            line = line.mid(close + 1).trimmed();
            qint64 timeMs = 0;
            if (parseLrcTimeTag(tag, &timeMs)) {
                times << timeMs;
                continue;
            }
            if (tag.startsWith(QStringLiteral("offset:"), Qt::CaseInsensitive)) {
                bool ok = false;
                const int adjustment = tag.mid(7).trimmed().toInt(&ok);
                if (ok) offsetMs = adjustment;
            }
            // 其余 [ar:] / [ti:] 等元数据标签直接忽略，不当作歌词。
        }
        if (!times.isEmpty()) {
            if (line.isEmpty()) continue;
            for (qint64 timeMs : times) {
                LyricLine entry;
                entry.timeMs = qMax<qint64>(0, timeMs + offsetMs);
                entry.text = line;
                tagged << entry;
            }
        } else if (!line.isEmpty()) {
            plain << line;
        }
    }

    if (!tagged.isEmpty()) {
        std::stable_sort(tagged.begin(), tagged.end(), [](const LyricLine &a, const LyricLine &b) {
            return a.timeMs < b.timeMs;
        });
        return tagged;
    }
    QList<LyricLine> fallback;
    for (int i = 0; i < plain.size(); ++i) {
        LyricLine entry;
        entry.timeMs = plain.isEmpty() ? 0 : t.durationMs / plain.size() * i;
        entry.text = plain.at(i);
        fallback << entry;
    }
    return fallback;
}

// 从库内文件名还原曲目名：文件名形如「曲目名-8位短哈希.lrc」，孤儿文件据此显示来源曲目。
QString lyricsTitleFromLibraryFile(const QString &path)
{
    QString title = QFileInfo(path).completeBaseName();
    const int dash = title.lastIndexOf(QLatin1Char('-'));
    if (dash > 0 && title.size() - dash - 1 == 8) {
        const QString token = title.mid(dash + 1);
        bool isHash = true;
        for (const QChar &ch : token) {
            if (!ch.isDigit() && (ch < QLatin1Char('a') || ch > QLatin1Char('f'))) {
                isHash = false;
                break;
            }
        }
        if (isHash) {
            title = title.left(dash);
        }
    }
    return title.isEmpty() ? QStringLiteral("未知曲目") : title;
}

QIcon colorChipIcon(const QColor &color)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter painter(&pm);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(4, 4, 24, 24, 7, 7);
    painter.end();
    return QIcon(pm);
}

QIcon themeSwatchIcon(const Theme::ThemeSpec &spec)
{
    QPixmap pm(30, 22);
    pm.fill(spec.bgBase.isValid() ? spec.bgBase : QColor(Qt::black));
    QPainter painter(&pm);
    painter.fillRect(0, 15, 30, 7, spec.buttonA.isValid() ? spec.buttonA : QColor(Qt::white));
    painter.end();
    return QIcon(pm);
}

class BackgroundWidget : public QWidget
{
public:
    explicit BackgroundWidget(QWidget *parent = nullptr) : QWidget(parent) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        const Theme::Palette &p = Theme::palette();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), p.bgBase);

        const qreal w = width();
        const qreal h = height();
        auto glow = [&](qreal cx, qreal cy, qreal r, const QColor &color) {
            QRadialGradient g(QPointF(w * cx, h * cy), r * std::min(w, h));
            g.setColorAt(0, color);
            g.setColorAt(1, QColor(0, 0, 0, 0));
            painter.fillRect(rect(), g);
        };
        glow(0.08, -0.12, 0.62, p.glowA);
        glow(1.08, 0.04, 0.56, p.glowB);
        glow(0.56, 1.18, 0.52, p.glowC);

        painter.setPen(p.dot);
        for (qreal x = 13; x < w; x += 26) {
            for (qreal y = 13; y < h; y += 26) {
                painter.drawEllipse(QPointF(x, y), 0.8, 0.8);
            }
        }
    }
};

// 侧栏条目类型
enum SidebarKind { SidebarAll = 0, SidebarPlaylist = 1, SidebarDir = 2, SidebarAddDir = 3 };
// 侧栏行内操作
enum SidebarAction { SidebarActionNone = 0, SidebarActionRename = 1, SidebarActionRemove = 2 };
// 侧栏条目数据角色
enum SidebarRoles {
    KindRole = Qt::UserRole,
    IdRole,        // 播放列表 id / 目录 id
    TitleRole,     // 名称 / 目录路径
    CountRole,     // 歌曲数
    DirCountRole,  // 播放列表下的目录数
    ActiveRole,    // 是否为当前筛选的播放列表
    OwnerRole      // 目录所属的播放列表 id
};

class PlaylistDelegate : public QStyledItemDelegate
{
public:
    explicit PlaylistDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    // 行内操作的命中区域，绘制与点击共用
    static QRect renameRect(const QRect &itemRect)
    {
        const int cy = itemRect.center().y();
        return QRect(itemRect.right() - 58, cy - 12, 24, 24);
    }

    static QRect removeRect(const QRect &itemRect, int kind)
    {
        const int cy = itemRect.center().y();
        if (kind == SidebarPlaylist) {
            return QRect(itemRect.right() - 32, cy - 12, 24, 24);
        }
        return QRect(itemRect.right() - 28, cy - 10, 20, 20);
    }

    static int actionAt(const QRect &itemRect, int kind, const QPoint &pos)
    {
        if (kind == SidebarPlaylist && renameRect(itemRect).contains(pos)) {
            return SidebarActionRename;
        }
        if ((kind == SidebarPlaylist || kind == SidebarDir) && removeRect(itemRect, kind).contains(pos)) {
            return SidebarActionRemove;
        }
        return SidebarActionNone;
    }

protected:
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const int kind = index.data(KindRole).toInt();
        const QRect r = option.rect;
        const bool active = index.data(ActiveRole).toBool();
        const bool hover = option.state & QStyle::State_MouseOver;
        const Theme::Palette &p = Theme::palette();

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (kind == SidebarDir) {
            paintDir(painter, r, index, hover, p);
        } else if (kind == SidebarAddDir) {
            paintAddDir(painter, r, hover, p);
        } else {
            paintEntry(painter, r, index, kind, active, hover, p);
        }
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &index) const override
    {
        const int kind = index.data(KindRole).toInt();
        if (kind == SidebarDir) return QSize(10, 34);
        if (kind == SidebarAddDir) return QSize(10, 32);
        return QSize(10, 48);
    }

private:
    static void paintEntry(QPainter *painter, const QRect &r, const QModelIndex &index, int kind, bool active, bool hover,
                           const Theme::Palette &p)
    {
        const QRect box = r.adjusted(0, 2, 0, -2);
        painter->setPen(Qt::NoPen);
        if (active) {
            QLinearGradient g(box.topLeft(), box.topRight());
            g.setColorAt(0, Theme::withAlpha(p.accentBase, 56));
            g.setColorAt(1, Theme::withAlpha(p.accentBase, 14));
            painter->setBrush(g);
            painter->drawRoundedRect(box, 12, 12);
            painter->setPen(Theme::withAlpha(p.accentBase, 108));
            painter->drawRoundedRect(box, 12, 12);
        } else if (hover) {
            painter->setBrush(p.hover);
            painter->drawRoundedRect(box, 12, 12);
        }

        const QIcon ico = Icons::icon(kind == SidebarAll ? QStringLiteral("list") : QStringLiteral("music"),
                                      (active ? p.accentLight : p.textMuted).name());
        ico.paint(painter, QRect(box.left() + 10, box.center().y() - 8, 16, 16));

        const int textLeft = box.left() + 36;
        const int actionSpace = kind == SidebarPlaylist ? 60 : 8;
        const int textWidth = box.width() - 36 - actionSpace;
        QFont name = painter->font();
        name.setFamily(QStringLiteral("Microsoft YaHei UI"));
        name.setPixelSize(13);
        name.setWeight(QFont::Medium);
        painter->setFont(name);
        painter->setPen(active ? p.textBright : (hover ? p.textPrimary : p.textSoft));
        const QString title = index.data(TitleRole).toString();
        painter->drawText(QRect(textLeft, box.top() + 4, textWidth, 19), Qt::AlignLeft | Qt::AlignVCenter,
                          painter->fontMetrics().elidedText(title, Qt::ElideRight, textWidth));

        QFont small = painter->font();
        small.setPixelSize(10);
        painter->setFont(small);
        painter->setPen(p.textFaint);
        QString count = QStringLiteral("%1 首").arg(index.data(CountRole).toInt());
        if (kind == SidebarPlaylist) {
            count += QStringLiteral(" · %1 目录").arg(index.data(DirCountRole).toInt());
        }
        painter->drawText(QRect(textLeft, box.top() + 23, textWidth, 15), Qt::AlignLeft | Qt::AlignVCenter, count);

        if (kind == SidebarPlaylist && hover) {
            const QRect renameHit = renameRect(r);
            Icons::icon(QStringLiteral("pencil"), p.textMuted.name())
                .paint(painter, QRect(renameHit.center().x() - 7, renameHit.center().y() - 7, 14, 14));
            const QRect removeHit = removeRect(r, kind);
            Icons::icon(QStringLiteral("close"), p.textMuted.name())
                .paint(painter, QRect(removeHit.center().x() - 7, removeHit.center().y() - 7, 14, 14));
        }
    }

    // 选中播放列表后展开的目录行
    static void paintDir(QPainter *painter, const QRect &r, const QModelIndex &index, bool hover, const Theme::Palette &p)
    {
        const QRect box(r.left() + 26, r.top() + 3, r.width() - 26, r.height() - 6);
        painter->setPen(p.lineSoft);
        painter->setBrush(p.control);
        painter->drawRoundedRect(box, 9, 9);

        QFont mono = painter->font();
        mono.setFamily(QStringLiteral("Consolas"));
        mono.setPixelSize(11);
        painter->setFont(mono);
        painter->setPen(p.textMuted);
        const QRect textRect = box.adjusted(8, 0, -22, 0);
        const QString path = index.data(TitleRole).toString();
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                          painter->fontMetrics().elidedText(path, Qt::ElideMiddle, textRect.width()));

        if (hover) {
            const QRect hit = removeRect(r, SidebarDir);
            Icons::icon(QStringLiteral("close"), p.textMuted.name())
                .paint(painter, QRect(hit.center().x() - 6, hit.center().y() - 6, 12, 12));
        }
    }

    static void paintAddDir(QPainter *painter, const QRect &r, bool hover, const Theme::Palette &p)
    {
        const QRect box(r.left() + 26, r.top() + 4, r.width() - 26, r.height() - 8);
        painter->setBrush(hover ? QBrush(p.hover) : Qt::NoBrush);
        QPen pen(hover ? p.textFaint : p.line);
        pen.setStyle(Qt::DashLine);
        painter->setPen(pen);
        painter->drawRoundedRect(box, 9, 9);

        Icons::icon(QStringLiteral("plus"), (hover ? p.textPrimary : p.textMuted).name())
            .paint(painter, QRect(box.left() + 8, box.center().y() - 5, 11, 11));

        QFont small = painter->font();
        small.setFamily(QStringLiteral("Microsoft YaHei UI"));
        small.setPixelSize(11);
        painter->setFont(small);
        painter->setPen(hover ? p.textPrimary : p.textFaint);
        painter->drawText(box.adjusted(23, 0, -8, 0), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("添加目录（递归索引）"));
    }
};

// 文本输入弹层（对应 Demo 的 .modal），带主窗口遮罩由调用方负责
class PromptDialog : public QDialog
{
public:
    using Validator = std::function<bool(const QString &, QString *)>;

    PromptDialog(QWidget *parent, const QString &title, const QString &label,
                 const QString &placeholder, Validator validator)
        : QDialog(parent)
        , m_validator(std::move(validator))
    {
        setObjectName(QStringLiteral("modalPanel"));
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setModal(true);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(22, 22, 22, 22);
        layout->setSpacing(14);

        auto *titleLabel = new QLabel(title, this);
        titleLabel->setObjectName(QStringLiteral("modalTitle"));
        auto *fieldLabel = new QLabel(label, this);
        fieldLabel->setObjectName(QStringLiteral("fieldLabel"));
        m_edit = new QLineEdit(this);
        m_edit->setPlaceholderText(placeholder);
        m_edit->setMinimumWidth(300);
        m_error = new QLabel(this);
        m_error->setObjectName(QStringLiteral("fieldError"));
        m_error->setWordWrap(true);
        m_error->hide();

        auto *cancel = new QPushButton(QStringLiteral("取消"), this);
        cancel->setObjectName(QStringLiteral("btnGhost"));
        m_confirm = new QPushButton(QStringLiteral("创建"), this);
        m_confirm->setObjectName(QStringLiteral("btnPrimary"));
        m_confirm->setDefault(true);
        auto *actions = new QHBoxLayout;
        actions->addStretch(1);
        actions->addWidget(cancel);
        actions->addWidget(m_confirm);

        layout->addWidget(titleLabel);
        layout->addWidget(fieldLabel);
        layout->addWidget(m_edit);
        layout->addWidget(m_error);
        layout->addLayout(actions);

        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(m_confirm, &QPushButton::clicked, this, [this] { tryAccept(); });
        connect(m_edit, &QLineEdit::returnPressed, this, [this] { tryAccept(); });
        connect(m_edit, &QLineEdit::textChanged, this, [this] { m_error->hide(); });

        m_edit->setFocus();
    }

    QString value() const { return m_edit->text().trimmed(); }

    void setConfirmText(const QString &text) { m_confirm->setText(text); }

    void setInitialValue(const QString &value)
    {
        m_edit->setText(value);
        if (!value.isEmpty()) {
            m_edit->selectAll();
        }
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        // 半透明顶层窗口不会自动绘制样式表背景（WA_TranslucentBackground 连带 WA_NoSystemBackground），
        // 需要手动画面板底色与圆角边框
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const Theme::Palette &p = Theme::palette();
        QLinearGradient g(0, 0, 0, height());
        g.setColorAt(0, p.modalPanelA);
        g.setColorAt(1, p.modalPanelB);
        painter.setPen(p.line);
        painter.setBrush(g);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 18, 18);
    }

private:
    void tryAccept()
    {
        QString error;
        if (m_validator && !m_validator(value(), &error)) {
            m_error->setText(error);
            m_error->show();
            return;
        }
        accept();
    }

    QLineEdit *m_edit = nullptr;
    QLabel *m_error = nullptr;
    QPushButton *m_confirm = nullptr;
    Validator m_validator;
};

// 移除确认弹层（对应 Demo 的 .modal），样式与新建/重命名弹层一致
class ConfirmDialog : public QDialog
{
public:
    ConfirmDialog(QWidget *parent, const QString &title, const QString &message, const QString &confirmText)
        : QDialog(parent)
    {
        setObjectName(QStringLiteral("modalPanel"));
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setModal(true);
        setMinimumWidth(360);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(22, 22, 22, 22);
        layout->setSpacing(14);

        auto *titleLabel = new QLabel(title, this);
        titleLabel->setObjectName(QStringLiteral("modalTitle"));
        auto *descLabel = new QLabel(message, this);
        descLabel->setObjectName(QStringLiteral("modalDesc"));
        descLabel->setWordWrap(true);
        descLabel->setMinimumWidth(316);

        auto *cancel = new QPushButton(QStringLiteral("取消"), this);
        cancel->setObjectName(QStringLiteral("btnGhost"));
        cancel->setDefault(true);
        auto *confirm = new QPushButton(confirmText, this);
        confirm->setObjectName(QStringLiteral("btnPrimary"));
        auto *actions = new QHBoxLayout;
        actions->addStretch(1);
        actions->addWidget(cancel);
        actions->addWidget(confirm);

        layout->addWidget(titleLabel);
        layout->addWidget(descLabel);
        layout->addLayout(actions);

        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(confirm, &QPushButton::clicked, this, &QDialog::accept);
        cancel->setFocus();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const Theme::Palette &p = Theme::palette();
        QLinearGradient g(0, 0, 0, height());
        g.setColorAt(0, p.modalPanelA);
        g.setColorAt(1, p.modalPanelB);
        painter.setPen(p.line);
        painter.setBrush(g);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 18, 18);
    }
};

class TrackDelegate : public QStyledItemDelegate
{
public:
    explicit TrackDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    // 悬停行号由外部维护（表格的 MouseOver 只对单个单元格生效）
    void setHoverRowSource(const int *row) { m_hoverRow = row; }

    // 行首播放按钮的命中区域（与绘制位置共用，避免点错就误播放）
    static QRect playHitRect(const QRect &cellRect)
    {
        return QRect(cellRect.left() + 2, cellRect.top(), 26, cellRect.height());
    }

    // 播放三角（悬停或选中时出现在序号左侧）
    static void drawPlayGlyph(QPainter *painter, const QRectF &box, const QColor &color)
    {
        const qreal h = qMin(box.height(), 13.0);
        const qreal w = h * 0.92;
        const QRectF tri(box.center().x() - w / 2 - 1, box.center().y() - h / 2, w, h);
        QPolygonF points;
        points << QPointF(tri.left(), tri.top());
        points << QPointF(tri.left(), tri.bottom());
        points << QPointF(tri.right(), tri.center().y());
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        painter->drawPolygon(points);
    }

    // 行首播放按钮依赖鼠标位置，悬停行由 MainWindow 统一维护
    bool isRowHovered(const QStyleOptionViewItem &option, const QModelIndex &index) const
    {
        if (option.state & QStyle::State_MouseOver) {
            return true;
        }
        if (!m_hoverRow) {
            return false;
        }
        return *m_hoverRow == index.row();
    }

protected:
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const Track track = index.data(Qt::UserRole).value<Track>();
        const bool selected = index.data(Qt::UserRole + 1).toBool();  // 列表中被选中（只影响高亮）
        const bool playing = index.data(Qt::UserRole + 2).toBool();  // 正在播放
        const bool current = index.data(Qt::UserRole + 4).toBool();  // 播放器面板当前显示
        const bool hovered = isRowHovered(option, index);
        const QRect r = option.rect;
        const Theme::Palette &p = Theme::palette();

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);

        if (playing) {
            // 渐变以整个可视区域为基准，保证同一行各单元格的高亮连成一体
            const int viewWidth = option.widget ? option.widget->width() : r.right() + 1;
            QLinearGradient g(0, 0, viewWidth, 0);
            g.setColorAt(0, Theme::withAlpha(p.accentBase, 51));
            g.setColorAt(0.7, Theme::withAlpha(p.accentBase, 8));
            g.setColorAt(1, Theme::withAlpha(p.accentBase, 0));
            painter->setBrush(g);
            painter->drawRect(r);
            if (index.column() == 0) {
                painter->fillRect(QRect(r.left(), r.top(), 3, r.height()), p.accentBase);
            }
        } else if (selected) {
            // 选中但未播放：更轻的高亮，只表示“当前选中”，不影响正在播放的声音
            const int viewWidth = option.widget ? option.widget->width() : r.right() + 1;
            QLinearGradient g(0, 0, viewWidth, 0);
            g.setColorAt(0, Theme::withAlpha(p.accentBase, 26));
            g.setColorAt(0.7, Theme::withAlpha(p.accentBase, 5));
            g.setColorAt(1, Theme::withAlpha(p.accentBase, 0));
            painter->setBrush(g);
            painter->drawRect(r);
            if (index.column() == 0) {
                painter->fillRect(QRect(r.left(), r.top(), 3, r.height()), Theme::withAlpha(p.accentBase, 130));
            }
        } else if (hovered) {
            painter->setBrush(p.hover);
            painter->drawRect(r);
        }
        // 行分隔线（最后一行不画）
        if (index.row() + 1 < index.model()->rowCount(index.parent())) {
            painter->setBrush(p.rowBorder);
            painter->drawRect(QRect(r.left(), r.bottom(), r.width(), 1));
        }

        switch (index.column()) {
        case 0: {
            if (playing) {
                const int phase = (QTime::currentTime().msec() / 110) % 24;
                const int hs[4] = {6, 11, 4, 9};
                QLinearGradient g(0, r.bottom(), 0, r.top());
                g.setColorAt(0, p.accentBase);
                g.setColorAt(1, p.accentLight);
                painter->setBrush(g);
                int x = r.left() + 26;
                for (int i = 0; i < 4; ++i) {
                    const int wave = qAbs(11 - ((phase + i * 5) % 24));
                    const int h = 4 + (hs[i] - 4) * (wave / 11.0);
                    painter->drawRoundedRect(QRectF(x, r.center().y() - h / 2.0, 3, h), 1.5, 1.5);
                    x += 5;
                }
            } else {
                painter->setPen(p.textFaint);
                QFont mono = painter->font();
                mono.setFamily(QStringLiteral("Consolas"));
                mono.setPixelSize(12);
                painter->setFont(mono);
                painter->drawText(r.adjusted(0, 0, -14, 0), Qt::AlignRight | Qt::AlignVCenter,
                                  QStringLiteral("%1").arg(index.row() + 1, 2, 10, QLatin1Char('0')));
                // 悬停 / 选中时，行首出现播放按钮：只有点它才会播放
                if (selected || hovered) {
                    drawPlayGlyph(painter, playHitRect(r), selected ? p.accentLight : p.textMuted);
                }
            }
            break;
        }
        case 1: {
            painter->setPen((playing || selected || current) ? p.textBright : p.textPrimary);
            QFont title = painter->font();
            title.setFamily(QStringLiteral("Microsoft YaHei UI"));
            title.setPixelSize(14);
            title.setWeight(QFont::Medium);
            painter->setFont(title);
            painter->drawText(QRect(r.left() + 14, r.top() + 3, r.width() - 26, 20), Qt::AlignLeft | Qt::AlignVCenter, track.title);

            // 第二行：格式徽标（与 Demo .fmt 一致）+ 采样率
            const int subTop = r.top() + 24;
            const int subHeight = 16;
            QFont chipFont = painter->font();
            chipFont.setFamily(QStringLiteral("Consolas"));
            chipFont.setPixelSize(10);
            painter->setFont(chipFont);
            const int chipWidth = painter->fontMetrics().horizontalAdvance(track.format) + 10;
            const QRectF chip(r.left() + 14, subTop + (subHeight - 16) / 2.0, chipWidth, 16);
            painter->setPen(Qt::NoPen);
            painter->setBrush(p.chipBg);
            painter->drawRoundedRect(chip, 4, 4);
            painter->setPen(p.textSoft);
            painter->drawText(chip, Qt::AlignCenter, track.format);

            QFont rateFont = painter->font();
            rateFont.setFamily(QStringLiteral("Microsoft YaHei UI"));
            rateFont.setPixelSize(11);
            painter->setFont(rateFont);
            painter->setPen(p.textFaint);
            painter->drawText(QRect(int(chip.right()) + 8, subTop, r.width() - 26 - chipWidth, subHeight),
                              Qt::AlignLeft | Qt::AlignVCenter, track.sampleRate);
            break;
        }
        case 2: {
            QFont mono = painter->font();
            mono.setFamily(QStringLiteral("Consolas"));
            mono.setPixelSize(12);
            painter->setFont(mono);
            painter->setPen(p.textMuted);
            const QString elided = painter->fontMetrics().elidedText(track.dirPath, Qt::ElideMiddle, r.width() - 28);
            painter->drawText(r.adjusted(14, 0, -14, 0), Qt::AlignLeft | Qt::AlignVCenter, elided);
            break;
        }
        case 3: {
            QFont mono = painter->font();
            mono.setFamily(QStringLiteral("Consolas"));
            mono.setPixelSize(11);
            painter->setFont(mono);
            painter->setPen(p.textMuted);
            painter->drawText(r.adjusted(0, 0, -14, 0), Qt::AlignRight | Qt::AlignVCenter, formatMs(track.durationMs));
            break;
        }
        default:
            break;
        }
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return QSize(10, kRowHeight);
    }

private:
    const int *m_hoverRow = nullptr;
};

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_player(new PlayerCore(this))
{
    qRegisterMetaType<Track>("Track");
    setWindowTitle(QStringLiteral("Vuque Player"));
    setWindowIcon(QIcon(QStringLiteral(":/resources/vuque_player-ico.svg")));
    // 原生标题栏无法被 Qt 样式表着色，改为自绘标题栏以跟随主题
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint | Qt::WindowMinMaxButtonsHint);
    resize(1240, 820);
    setMinimumSize(900, 620);

    buildUi();
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, &MainWindow::onSystemSchemeChanged);
#endif
    applyStyle();
    loadLibrary();

    connect(m_player, &PlayerCore::endReached, this, &MainWindow::onEndReached);
    connect(m_player, &PlayerCore::errorOccurred, this, [this](const QString &message) {
        m_playing = false;
        refreshPlayer();
        refreshTable();
        QMessageBox::warning(this, QStringLiteral("播放失败"), message);
    });
    m_timer = new QTimer(this);
    m_timer->setInterval(250);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::updatePosition);
    m_timer->start();

    auto *space = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(space, &QShortcut::activated, this, &MainWindow::togglePlay);
    auto *slash = new QShortcut(QKeySequence(Qt::Key_Slash), this);
    connect(slash, &QShortcut::activated, this, &MainWindow::focusSearch);
    auto *detail = new QShortcut(QKeySequence(QStringLiteral("Ctrl+D")), this);
    connect(detail, &QShortcut::activated, this, [this] {
        if (m_viewMode == UiViewMode::ListView && m_currentIndex >= 0) {
            showDetail();
        } else {
            showList();
        }
    });
    auto *left = new QShortcut(QKeySequence(Qt::Key_Left), this);
    connect(left, &QShortcut::activated, this, [this] {
        if (m_seek) {
            m_seek->setValue(qMax(0, m_seek->value() - 5));
            onSeekReleased();
        }
    });
    auto *right = new QShortcut(QKeySequence(Qt::Key_Right), this);
    connect(right, &QShortcut::activated, this, [this] {
        if (m_seek) {
            m_seek->setValue(qMin(m_seek->maximum(), m_seek->value() + 5));
            onSeekReleased();
        }
    });
    // 布局完成后再按真实宽度刷新一次省略文本
    QMetaObject::invokeMethod(this, [this] { refreshPlayer(); }, Qt::QueuedConnection);
}

void MainWindow::buildUi()
{
    auto *central = new BackgroundWidget(this);
    setCentralWidget(central);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ---------- 自绘标题栏 ----------
    m_titleBar = new QWidget(central);
    m_titleBar->setObjectName(QStringLiteral("titleBar"));
    m_titleBar->setFixedHeight(34);
    m_titleBar->installEventFilter(this);
    auto *titleLayout = new QHBoxLayout(m_titleBar);
    titleLayout->setContentsMargins(12, 0, 4, 0);
    titleLayout->setSpacing(8);

    auto *windowIcon = new QLabel(m_titleBar);
    windowIcon->setPixmap(QIcon(QStringLiteral(":/resources/vuque_player-ico.svg")).pixmap(16, 16));
    auto *windowTitle = new QLabel(QStringLiteral("Vuque Player"), m_titleBar);
    windowTitle->setObjectName(QStringLiteral("windowTitle"));
    titleLayout->addWidget(windowIcon);
    titleLayout->addWidget(windowTitle);
    titleLayout->addStretch(1);

    m_minimizeBtn = new QToolButton(m_titleBar);
    m_maximizeBtn = new QToolButton(m_titleBar);
    m_closeBtn = new QToolButton(m_titleBar);
    m_minimizeBtn->setObjectName(QStringLiteral("winBtn"));
    m_maximizeBtn->setObjectName(QStringLiteral("winBtn"));
    m_closeBtn->setObjectName(QStringLiteral("closeBtn"));
    m_minimizeBtn->setToolTip(QStringLiteral("最小化"));
    m_maximizeBtn->setToolTip(QStringLiteral("最大化 / 还原"));
    m_closeBtn->setToolTip(QStringLiteral("关闭"));
    for (auto *b : {m_minimizeBtn, m_maximizeBtn, m_closeBtn}) {
        b->setCursor(Qt::PointingHandCursor);
        b->setToolButtonStyle(Qt::ToolButtonIconOnly);
        b->setIconSize(QSize(12, 12));
    }
    connect(m_minimizeBtn, &QToolButton::clicked, this, [this] { showMinimized(); });
    connect(m_maximizeBtn, &QToolButton::clicked, this, &MainWindow::toggleMaximize);
    connect(m_closeBtn, &QToolButton::clicked, this, [this] { close(); });
    titleLayout->addWidget(m_minimizeBtn);
    titleLayout->addWidget(m_maximizeBtn);
    titleLayout->addWidget(m_closeBtn);
    rootLayout->addWidget(m_titleBar);

    m_shell = new QFrame(central);
    m_shell->setObjectName(QStringLiteral("shell"));
    rootLayout->addWidget(m_shell, 1);

    auto *shellLayout = new QHBoxLayout(m_shell);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);

    // ---------- 侧栏 ----------
    auto *sidebar = new QWidget(m_shell);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(236);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(14, 14, 14, 12);
    sideLayout->setSpacing(14);

    auto *brand = new QWidget(sidebar);
    auto *brandLayout = new QHBoxLayout(brand);
    brandLayout->setContentsMargins(0, 0, 0, 0);
    brandLayout->setSpacing(12);
    auto *mark = new QLabel(brand);
    mark->setFixedSize(36, 36);
    mark->setPixmap(QIcon(QStringLiteral(":/resources/vuque_player-ico.svg")).pixmap(36, 36));
    mark->setAlignment(Qt::AlignCenter);
    mark->setStyleSheet(QString());
    auto *brandText = new QVBoxLayout;
    auto *brandName = new QLabel(QStringLiteral("Vueque"), brand);
    brandName->setObjectName(QStringLiteral("brandName"));
    auto *brandSub = new QLabel(QStringLiteral("LOCAL LIBRARY"), brand);
    brandSub->setObjectName(QStringLiteral("brandSub"));
    brandText->addWidget(brandName);
    brandText->addWidget(brandSub);
    brandLayout->addWidget(mark);
    brandLayout->addLayout(brandText);
    sideLayout->addWidget(brand);

    auto *plSection = new QWidget(sidebar);
    auto *plLayout = new QVBoxLayout(plSection);
    plLayout->setContentsMargins(0, 0, 0, 0);
    plLayout->setSpacing(10);
    auto *plHead = new QHBoxLayout;
    auto *plTitle = new QLabel(QStringLiteral("播放列表"), plSection);
    plTitle->setObjectName(QStringLiteral("sideTitle"));
    m_plCountBadge = new QLabel(QStringLiteral("0"), plSection);
    m_plCountBadge->setObjectName(QStringLiteral("sideCount"));
    plHead->addWidget(plTitle);
    plHead->addStretch();
    plHead->addWidget(m_plCountBadge);
    plLayout->addLayout(plHead);

    m_plList = new QListWidget(plSection);
    m_plList->setObjectName(QStringLiteral("playlistList"));
    m_plList->setItemDelegate(new PlaylistDelegate(m_plList));
    m_plList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_plList->setFocusPolicy(Qt::NoFocus);
    m_plList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_plList->viewport()->installEventFilter(this);
    connect(m_plList, &QListWidget::itemClicked, this, &MainWindow::onPlaylistClicked);
    plLayout->addWidget(m_plList, 1);

    m_addBtn = new QPushButton(Icons::icon(QStringLiteral("plus"), QStringLiteral("#ffffff")), QStringLiteral("新建播放列表"), plSection);
    m_addBtn->setObjectName(QStringLiteral("btnAdd"));
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::createPlaylist);
    plLayout->addWidget(m_addBtn);
    sideLayout->addWidget(plSection, 1);

    auto *foot = new QWidget(sidebar);
    foot->setObjectName(QStringLiteral("sideFoot"));
    auto *footLayout = new QHBoxLayout(foot);
    footLayout->setContentsMargins(0, 14, 0, 8);
    footLayout->setSpacing(8);
    // 与 demo 一致：歌词管理 / 设置等宽并排，小尺寸小字号。
    m_lyricsMgrBtn = new QToolButton(foot);
    m_lyricsMgrBtn->setObjectName(QStringLiteral("lyricsMgrBtn"));
    m_lyricsMgrBtn->setText(QStringLiteral("歌词管理"));
    m_lyricsMgrBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_lyricsMgrBtn->setIconSize(QSize(13, 13));
    m_lyricsMgrBtn->setCursor(Qt::PointingHandCursor);
    m_lyricsMgrBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_lyricsMgrBtn, &QToolButton::clicked, this, &MainWindow::showLyricsMgr);
    footLayout->addWidget(m_lyricsMgrBtn);

    m_settingsBtn = new QToolButton(foot);
    m_settingsBtn->setObjectName(QStringLiteral("settingsBtn"));
    m_settingsBtn->setText(QStringLiteral("设置"));
    m_settingsBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_settingsBtn->setIconSize(QSize(13, 13));
    m_settingsBtn->setPopupMode(QToolButton::InstantPopup);
    m_settingsBtn->setCursor(Qt::PointingHandCursor);
    m_settingsBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    footLayout->addWidget(m_settingsBtn);
    sideLayout->addWidget(foot);
    shellLayout->addWidget(sidebar);

    // ---------- 主区 ----------
    auto *main = new QWidget(m_shell);
    auto *mainLayout = new QVBoxLayout(main);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 列表模式顶部区域：标题、统计、搜索
    m_topbar = new QWidget(main);
    m_topbar->setObjectName(QStringLiteral("topbar"));
    auto *topLayout = new QHBoxLayout(m_topbar);
    topLayout->setContentsMargins(16, 10, 16, 10);
    topLayout->setSpacing(14);
    auto *titleBox = new QHBoxLayout;
    m_viewTitle = new QLabel(QStringLiteral("全部歌曲"), m_topbar);
    m_viewTitle->setObjectName(QStringLiteral("viewTitle"));
    m_trackChip = new QLabel(QStringLiteral("0 首"), m_topbar);
    m_trackChip->setObjectName(QStringLiteral("chip"));
    titleBox->addWidget(m_viewTitle);
    titleBox->addWidget(m_trackChip);
    topLayout->addLayout(titleBox);
    topLayout->addStretch(1);

    m_searchBox = new QWidget(m_topbar);
    m_searchBox->setObjectName(QStringLiteral("search"));
    m_searchBox->setMaximumWidth(460);
    auto *searchLayout = new QHBoxLayout(m_searchBox);
    searchLayout->setContentsMargins(12, 0, 12, 0);
    searchLayout->setSpacing(8);
    m_searchIcon = new QLabel(m_searchBox);
    m_searchIcon->setPixmap(Icons::icon(QStringLiteral("search")).pixmap(15, 15));
    m_search = new QLineEdit(m_searchBox);
    m_search->setPlaceholderText(QStringLiteral("搜索歌曲或目录"));
    m_search->setMinimumWidth(160);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::onSearchChanged);
    searchLayout->addWidget(m_searchIcon);
    searchLayout->addWidget(m_search, 1);
    topLayout->addWidget(m_searchBox, 1);

    // 详情/歌词模式顶部区域：面包屑与模式操作
    m_contextBar = new QWidget(main);
    m_contextBar->setObjectName(QStringLiteral("contextBar"));
    auto *ctxLayout = new QHBoxLayout(m_contextBar);
    ctxLayout->setContentsMargins(16, 10, 16, 10);
    ctxLayout->setSpacing(14);
    m_contextCrumb = new QLabel(QStringLiteral("歌曲列表 / <b>歌曲详情</b>"), m_contextBar);
    m_contextCrumb->setObjectName(QStringLiteral("contextCrumb"));
    auto *ctxActions = new QHBoxLayout;
    ctxActions->setSpacing(8);
    m_backBtn = new QPushButton(Icons::icon(QStringLiteral("left")), QStringLiteral("返回列表"), m_contextBar);
    m_backBtn->setObjectName(QStringLiteral("btnGhost"));
    m_lyricsModeBtn = new QPushButton(Icons::icon(QStringLiteral("music")), QStringLiteral("歌词模式"), m_contextBar);
    m_lyricsModeBtn->setObjectName(QStringLiteral("btnGhost"));
    m_backDetailBtn = new QPushButton(Icons::icon(QStringLiteral("left")), QStringLiteral("返回详情"), m_contextBar);
    m_backDetailBtn->setObjectName(QStringLiteral("btnGhost"));
    m_backDetailBtn->hide();
    connect(m_backBtn, &QPushButton::clicked, this, &MainWindow::showList);
    connect(m_lyricsModeBtn, &QPushButton::clicked, this, &MainWindow::showLyrics);
    connect(m_backDetailBtn, &QPushButton::clicked, this, &MainWindow::showDetail);
    ctxActions->addWidget(m_backBtn);
    ctxActions->addWidget(m_lyricsModeBtn);
    ctxActions->addWidget(m_backDetailBtn);
    ctxLayout->addWidget(m_contextCrumb);
    ctxLayout->addStretch();
    ctxLayout->addLayout(ctxActions);

    // ---------- 播放器（与 Demo 一致：位于顶栏之上） ----------
    auto *player = new QWidget(main);
    player->setObjectName(QStringLiteral("player"));
    auto *playerLayout = new QVBoxLayout(player);
    playerLayout->setContentsMargins(16, 10, 16, 10);
    playerLayout->setSpacing(6);

    auto *row = new QHBoxLayout;
    row->setSpacing(16);
    m_npArt = new CoverArt(player);
    m_npArt->setFixedSize(52, 52);
    m_npArt->setRoundRadius(13);
    // 封面即播放按钮：点击它才真正开始播放
    m_npArt->setInteractive(true);
    m_npArt->setToolTip(QStringLiteral("点击播放 / 暂停"));
    connect(m_npArt, &CoverArt::playToggled, this, &MainWindow::togglePlay);
    row->addWidget(m_npArt);

    auto *metaBox = new QWidget(player);
    metaBox->setFixedWidth(256);
    auto *meta = new QVBoxLayout(metaBox);
    meta->setContentsMargins(0, 0, 0, 0);
    meta->setSpacing(5);
    m_npTitle = new QLabel(QStringLiteral("未选择歌曲"), metaBox);
    m_npTitle->setObjectName(QStringLiteral("npTitle"));
    auto *sub = new QHBoxLayout;
    sub->setSpacing(8);
    m_npState = new QLabel(QStringLiteral("● 已暂停"), metaBox);
    m_npState->setObjectName(QStringLiteral("live"));
    m_npState->setAlignment(Qt::AlignCenter);
    m_npDir = new QLabel(QStringLiteral("—"), metaBox);
    m_npDir->setObjectName(QStringLiteral("npDir"));
    // 路径可被压缩并截断，避免长路径把播放控制挤出窗口
    m_npDir->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *dot = new QLabel(QStringLiteral("·"), metaBox);
    dot->setObjectName(QStringLiteral("dot"));
    m_npFormat = new QLabel(QStringLiteral("—"), metaBox);
    m_npFormat->setObjectName(QStringLiteral("npFormat"));
    sub->addWidget(m_npState);
    sub->addWidget(m_npDir, 1);
    sub->addWidget(dot);
    sub->addWidget(m_npFormat);
    meta->addWidget(m_npTitle);
    meta->addLayout(sub);
    // 元信息固定 256px，播放控制位置不会随曲名长度变化
    row->addWidget(metaBox);

    auto *transport = new QHBoxLayout;
    transport->setSpacing(5);
    m_shuffleBtn = new QToolButton(player);
    m_prevBtn = new QToolButton(player);
    m_playBtn = new QToolButton(player);
    m_nextBtn = new QToolButton(player);
    m_repeatBtn = new QToolButton(player);
    m_shuffleBtn->setObjectName(QStringLiteral("iconBtn"));
    m_prevBtn->setObjectName(QStringLiteral("iconBtn"));
    m_nextBtn->setObjectName(QStringLiteral("iconBtn"));
    m_repeatBtn->setObjectName(QStringLiteral("iconBtn"));
    m_playBtn->setObjectName(QStringLiteral("playBtn"));
    for (auto *b : {m_shuffleBtn, m_prevBtn, m_playBtn, m_nextBtn, m_repeatBtn}) {
        b->setCursor(Qt::PointingHandCursor);
        b->setToolButtonStyle(Qt::ToolButtonIconOnly);
    }
    m_shuffleBtn->setCheckable(true);
    m_repeatBtn->setCheckable(true);
    m_shuffleBtn->setToolTip(QStringLiteral("随机播放：已关闭"));
    m_prevBtn->setToolTip(QStringLiteral("上一曲"));
    m_playBtn->setToolTip(QStringLiteral("播放（空格）"));
    m_nextBtn->setToolTip(QStringLiteral("下一曲"));
    m_repeatBtn->setToolTip(QStringLiteral("循环方式：列表循环"));
    m_shuffleBtn->setIcon(Icons::icon(QStringLiteral("shuffle")));
    m_prevBtn->setIcon(Icons::icon(QStringLiteral("prev")));
    m_nextBtn->setIcon(Icons::icon(QStringLiteral("next")));
    m_repeatBtn->setIcon(Icons::icon(QStringLiteral("repeat")));
    updatePlayIcon();
    connect(m_shuffleBtn, &QToolButton::clicked, this, &MainWindow::toggleShuffle);
    connect(m_prevBtn, &QToolButton::clicked, this, &MainWindow::playPrevious);
    connect(m_playBtn, &QToolButton::clicked, this, &MainWindow::togglePlay);
    connect(m_nextBtn, &QToolButton::clicked, this, &MainWindow::playNext);
    connect(m_repeatBtn, &QToolButton::clicked, this, &MainWindow::cycleRepeat);
    transport->addWidget(m_shuffleBtn);
    transport->addWidget(m_prevBtn);
    transport->addWidget(m_playBtn);
    transport->addWidget(m_nextBtn);
    transport->addWidget(m_repeatBtn);
    row->addLayout(transport);

    auto *volumeBox = new QHBoxLayout;
    volumeBox->setSpacing(8);
    m_muteBtn = new QToolButton(player);
    m_muteBtn->setObjectName(QStringLiteral("muteBtn"));
    m_muteBtn->setIcon(Icons::icon(QStringLiteral("volume")));
    m_muteBtn->setCursor(Qt::PointingHandCursor);
    m_muteBtn->setToolTip(QStringLiteral("静音"));
    connect(m_muteBtn, &QToolButton::clicked, this, &MainWindow::toggleMute);
    m_volume = new GradientSlider(Qt::Horizontal, player);
    m_volume->setObjectName(QStringLiteral("volumeSlider"));
    m_volume->setToolTip(QStringLiteral("音量"));
    m_volume->setFixedWidth(88);
    m_volume->setRange(0, 100);
    m_volume->setValue(m_volumeValue);
    connect(m_volume, &QSlider::valueChanged, this, &MainWindow::onVolumeChanged);
    volumeBox->addWidget(m_muteBtn);
    volumeBox->addWidget(m_volume);
    row->addLayout(volumeBox);

    // 视图切换按钮固定在播放器行最右（与 Demo 一致）
    row->addStretch(1);
    m_detailBtn = new QPushButton(Icons::icon(QStringLiteral("info")), QStringLiteral("详情"), player);
    m_detailBtn->setObjectName(QStringLiteral("btnGhost"));
    m_detailBtn->setCheckable(true);
    m_detailBtn->setMinimumWidth(84);
    m_detailBtn->setToolTip(QStringLiteral("查看歌曲详情"));
    connect(m_detailBtn, &QPushButton::clicked, this, &MainWindow::toggleDetail);
    row->addWidget(m_detailBtn);
    playerLayout->addLayout(row);

    auto *progressRow = new QHBoxLayout;
    progressRow->setSpacing(12);
    m_timeCurrent = new QLabel(QStringLiteral("00:00"), player);
    m_timeCurrent->setObjectName(QStringLiteral("time"));
    m_seek = new GradientSlider(Qt::Horizontal, player);
    m_seek->setObjectName(QStringLiteral("seekSlider"));
    m_seek->setToolTip(QStringLiteral("播放进度（← / → 快退 / 快进 5 秒）"));
    m_seek->setRange(0, 100);
    m_seek->setValue(0);
    m_timeTotal = new QLabel(QStringLiteral("00:00"), player);
    m_timeTotal->setObjectName(QStringLiteral("time"));
    connect(m_seek, &QSlider::sliderPressed, this, &MainWindow::onSeekStarted);
    connect(m_seek, &QSlider::sliderReleased, this, &MainWindow::onSeekReleased);
    progressRow->addWidget(m_timeCurrent);
    progressRow->addWidget(m_seek, 1);
    progressRow->addWidget(m_timeTotal);
    playerLayout->addLayout(progressRow);
    mainLayout->addWidget(player);
    mainLayout->addWidget(m_topbar);
    mainLayout->addWidget(m_contextBar);

    // ---------- 内容区 ----------
    m_content = new QStackedWidget(main);
    m_content->setObjectName(QStringLiteral("content"));

    auto *listView = new QWidget(m_content);
    auto *listLayout = new QVBoxLayout(listView);
    listLayout->setContentsMargins(12, 8, 12, 8);
    listLayout->setSpacing(8);

    m_table = new QTableWidget(listView);
    m_table->setObjectName(QStringLiteral("trackTable"));
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({QStringLiteral("序号"), QStringLiteral("歌曲名称"), QStringLiteral("所在目录"), QStringLiteral("时长")});
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->horizontalHeaderItem(0)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_table->horizontalHeaderItem(3)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    // 列宽由 updateColumnWidths() 按窗口宽度比例分配
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->installEventFilter(this);
    m_table->viewport()->installEventFilter(this);
    m_table->verticalHeader()->hide();
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    auto *trackDelegate = new TrackDelegate(m_table);
    trackDelegate->setHoverRowSource(&m_hoverRow);
    m_table->setItemDelegate(trackDelegate);
    connect(m_table, &QTableWidget::cellClicked, this, &MainWindow::onTableClicked);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, &MainWindow::onTableDoubleClicked);
    listLayout->addWidget(m_table, 1);

    m_emptyState = new QWidget(listView);
    m_emptyState->setObjectName(QStringLiteral("emptyState"));
    auto *emptyLayout = new QVBoxLayout(m_emptyState);
    emptyLayout->setAlignment(Qt::AlignCenter);
    emptyLayout->setSpacing(10);
    m_emptyIcon = new QLabel(m_emptyState);
    m_emptyIcon->setPixmap(Icons::icon(QStringLiteral("search"), QStringLiteral("#6b7089")).pixmap(34, 34));
    m_emptyIcon->setAlignment(Qt::AlignCenter);
    m_emptyTitle = new QLabel(QStringLiteral("没有找到匹配的歌曲"), m_emptyState);
    m_emptyTitle->setObjectName(QStringLiteral("emptyTitle"));
    m_emptyTitle->setAlignment(Qt::AlignCenter);
    m_emptyHint = new QLabel(QStringLiteral("换个关键词，或清除当前筛选。"), m_emptyState);
    m_emptyHint->setObjectName(QStringLiteral("emptyHint"));
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setWordWrap(true);
    m_clearBtn = new QPushButton(QStringLiteral("清除筛选"), m_emptyState);
    m_clearBtn->setObjectName(QStringLiteral("btnGhost"));
    connect(m_clearBtn, &QPushButton::clicked, this, [this] {
        m_query.clear();
        m_plFilter.clear();
        m_search->clear();
        m_page = 1;
        refreshPlaylists();
        refreshTable();
        saveConfig();
    });
    emptyLayout->addWidget(m_emptyIcon);
    emptyLayout->addWidget(m_emptyTitle);
    emptyLayout->addWidget(m_emptyHint);
    emptyLayout->addWidget(m_clearBtn, 0, Qt::AlignCenter);
    listLayout->addWidget(m_emptyState, 1);

    m_pager = new QWidget(listView);
    auto *pagerLayout = new QHBoxLayout(m_pager);
    pagerLayout->setContentsMargins(0, 0, 0, 0);
    m_pagerInfo = new QLabel(m_pager);
    m_pagerInfo->setObjectName(QStringLiteral("pagerInfo"));
    m_pagesLayout = new QHBoxLayout;
    m_pagesLayout->setSpacing(6);
    pagerLayout->addWidget(m_pagerInfo);
    pagerLayout->addStretch();
    pagerLayout->addLayout(m_pagesLayout);
    listLayout->addWidget(m_pager);
    m_content->addWidget(listView);

    auto *detailView = new QWidget(m_content);
    auto *detailScroll = new QScrollArea(detailView);
    detailScroll->setWidgetResizable(true);
    detailScroll->setFrameShape(QFrame::NoFrame);
    detailScroll->setObjectName(QStringLiteral("detailScroll"));
    detailScroll->setStyleSheet(QStringLiteral(
        "QScrollArea#detailScroll { background: transparent; border: 0; }"
        "QScrollArea#detailScroll > QWidget { background: transparent; }"
        "QWidget#detailInner { background: transparent; }"));
    detailScroll->viewport()->setAutoFillBackground(false);
    auto *detailInner = new QWidget(detailScroll);
    detailInner->setObjectName(QStringLiteral("detailInner"));
    detailInner->setAutoFillBackground(false);
    auto *detailLayout = new QVBoxLayout(detailInner);
    detailLayout->setContentsMargins(16, 10, 16, 10);
    detailLayout->setSpacing(12);

    // 左栏：封面 + 文件信息；右栏：标题 / 标签 / 元数据 / 歌词
    auto *detailBody = new QFrame(detailInner);
    m_detailBody = detailBody;
    detailBody->setObjectName(QStringLiteral("detailBody"));
    detailBody->installEventFilter(this);
    auto *bodyLayout = new QHBoxLayout(detailBody);
    bodyLayout->setContentsMargins(24, 20, 24, 22);
    bodyLayout->setSpacing(28);

    m_detailSide = new QWidget(detailBody);
    auto *detailSideLayout = new QVBoxLayout(m_detailSide);
    detailSideLayout->setContentsMargins(0, 0, 0, 0);
    detailSideLayout->setSpacing(20);
    m_detailArt = new CoverArt(m_detailSide);
    m_detailArt->setRoundRadius(20);
    m_detailArt->setFixedSize(280, 280);
    m_detailArt->setInteractive(true);
    m_detailArt->setToolTip(QStringLiteral("点击播放 / 暂停"));
    connect(m_detailArt, &CoverArt::playToggled, this, &MainWindow::togglePlay);
    detailSideLayout->addWidget(m_detailArt);
    m_detailFacts = new QWidget(m_detailSide);
    m_detailFacts->setObjectName(QStringLiteral("facts"));
    auto *factsLayout = new QGridLayout(m_detailFacts);
    factsLayout->setContentsMargins(16, 16, 16, 16);
    factsLayout->setHorizontalSpacing(20);
    factsLayout->setVerticalSpacing(14);
    factsLayout->setColumnStretch(0, 1);
    factsLayout->setColumnStretch(1, 1);
    detailSideLayout->addWidget(m_detailFacts);
    bodyLayout->addWidget(m_detailSide);

    auto *metaColumn = new QWidget(detailBody);
    auto *metaLayout = new QVBoxLayout(metaColumn);
    metaLayout->setContentsMargins(0, 0, 0, 0);
    metaLayout->setSpacing(16);

    auto *detailTitleBox = new QVBoxLayout;
    detailTitleBox->setSpacing(6);
    m_detailTitle = new QLabel(QStringLiteral("—"), metaColumn);
    m_detailTitle->setObjectName(QStringLiteral("detailTitle"));
    m_detailTitle->setWordWrap(true);
    m_detailFile = new QLabel(QStringLiteral("—"), metaColumn);
    m_detailFile->setObjectName(QStringLiteral("detailFile"));
    m_detailFile->setWordWrap(true);
    m_detailFile->setTextInteractionFlags(Qt::TextSelectableByMouse);
    detailTitleBox->addWidget(m_detailTitle);
    detailTitleBox->addWidget(m_detailFile);
    metaLayout->addLayout(detailTitleBox);

    m_detailChips = new QWidget(metaColumn);
    auto *chipsLayout = new QHBoxLayout(m_detailChips);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(8);
    metaLayout->addWidget(m_detailChips);

    m_detailMeta = new QWidget(metaColumn);
    auto *metaGrid = new QGridLayout(m_detailMeta);
    metaGrid->setContentsMargins(0, 0, 0, 0);
    metaGrid->setHorizontalSpacing(20);
    metaGrid->setVerticalSpacing(14);
    metaGrid->setColumnStretch(0, 1);
    metaGrid->setColumnStretch(1, 1);
    metaLayout->addWidget(m_detailMeta);

    auto *lyricsBox = new QFrame(metaColumn);
    lyricsBox->setObjectName(QStringLiteral("lyrics"));
    auto *lyricsLayout = new QVBoxLayout(lyricsBox);
    lyricsLayout->setContentsMargins(18, 16, 18, 16);
    lyricsLayout->setSpacing(10);
    auto *lyricsHeader = new QHBoxLayout;
    auto *lyricsTitle = new QLabel(QStringLiteral("歌词 · 滚动高亮随播放进度同步"), lyricsBox);
    lyricsTitle->setObjectName(QStringLiteral("lyricsTitle"));
    m_uploadLyricsBtn = new QPushButton(Icons::icon(QStringLiteral("plus")), QStringLiteral("上传歌词"), lyricsBox);
    m_uploadLyricsBtn->setObjectName(QStringLiteral("btnGhost"));
    connect(m_uploadLyricsBtn, &QPushButton::clicked, this, &MainWindow::uploadLyrics);
    lyricsHeader->addWidget(lyricsTitle);
    lyricsHeader->addStretch();
    lyricsHeader->addWidget(m_uploadLyricsBtn);
    lyricsLayout->addLayout(lyricsHeader);
    m_lyrics = new QListWidget(lyricsBox);
    m_lyrics->setObjectName(QStringLiteral("lyricsList"));
    m_lyrics->setSelectionMode(QAbstractItemView::NoSelection);
    m_lyrics->setFocusPolicy(Qt::NoFocus);
    m_lyrics->setMinimumHeight(200);
    lyricsLayout->addWidget(m_lyrics, 1);
    metaLayout->addWidget(lyricsBox, 1);

    bodyLayout->addWidget(metaColumn, 1);
    detailLayout->addWidget(detailBody);
    detailScroll->setWidget(detailInner);
    auto *detailOuterLayout = new QVBoxLayout(detailView);
    detailOuterLayout->setContentsMargins(0, 0, 0, 0);
    detailOuterLayout->addWidget(detailScroll);
    m_content->addWidget(detailView);

    // 歌词模式：只保留大歌词舞台，顶部操作由 m_contextBar 提供
    m_lyricsView = new QWidget(m_content);
    m_lyricsView->setObjectName(QStringLiteral("lyricsView"));
    auto *lyricsViewLayout = new QVBoxLayout(m_lyricsView);
    lyricsViewLayout->setContentsMargins(16, 10, 16, 10);
    m_lyricsStage = new QFrame(m_lyricsView);
    m_lyricsStage->setObjectName(QStringLiteral("lyricsStage"));
    auto *stageLayout = new QVBoxLayout(m_lyricsStage);
    stageLayout->setContentsMargins(48, 32, 48, 32);
    m_lyricsStageLines = new QListWidget(m_lyricsStage);
    m_lyricsStageLines->setObjectName(QStringLiteral("lyricsStageList"));
    m_lyricsStageLines->setSelectionMode(QAbstractItemView::NoSelection);
    m_lyricsStageLines->setFocusPolicy(Qt::NoFocus);
    m_lyricsStageLines->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_lyricsStageLines->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_lyricsStageLines->setSpacing(10);
    stageLayout->addWidget(m_lyricsStageLines);
    lyricsViewLayout->addWidget(m_lyricsStage);
    m_content->addWidget(m_lyricsView);

    // 歌词管理：库内歌词列表与空状态（对应 demo 的 #lyricsMgrView）
    m_lyricsMgrView = new QWidget(m_content);
    m_lyricsMgrView->setObjectName(QStringLiteral("lyricsMgrView"));
    auto *mgrLayout = new QVBoxLayout(m_lyricsMgrView);
    mgrLayout->setContentsMargins(12, 8, 12, 8);
    mgrLayout->setSpacing(8);

    m_lyricsTable = new QTableWidget(m_lyricsMgrView);
    m_lyricsTable->setObjectName(QStringLiteral("lyricsTable"));
    m_lyricsTable->setColumnCount(5);
    m_lyricsTable->setHorizontalHeaderLabels({QStringLiteral("序号"), QStringLiteral("歌曲名称"),
                                              QStringLiteral("库内文件"), QStringLiteral("上传时间"),
                                              QStringLiteral("操作")});
    m_lyricsTable->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_lyricsTable->horizontalHeaderItem(0)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lyricsTable->horizontalHeaderItem(3)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lyricsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_lyricsTable->horizontalHeader()->setStretchLastSection(false);
    m_lyricsTable->horizontalHeader()->setHighlightSections(false);
    m_lyricsTable->verticalHeader()->hide();
    m_lyricsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_lyricsTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_lyricsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_lyricsTable->setShowGrid(false);
    m_lyricsTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_lyricsTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_lyricsTable->viewport()->installEventFilter(this);
    mgrLayout->addWidget(m_lyricsTable, 1);

    m_lyricsMgrEmpty = new QWidget(m_lyricsMgrView);
    m_lyricsMgrEmpty->setObjectName(QStringLiteral("lyricsMgrEmpty"));
    auto *mgrEmptyLayout = new QVBoxLayout(m_lyricsMgrEmpty);
    mgrEmptyLayout->setAlignment(Qt::AlignCenter);
    mgrEmptyLayout->setSpacing(10);
    m_lyricsMgrEmptyIcon = new QLabel(m_lyricsMgrEmpty);
    m_lyricsMgrEmptyIcon->setPixmap(Icons::icon(QStringLiteral("music"), QStringLiteral("#6b7089")).pixmap(34, 34));
    m_lyricsMgrEmptyIcon->setAlignment(Qt::AlignCenter);
    auto *mgrEmptyTitle = new QLabel(QStringLiteral("歌词库还是空的"), m_lyricsMgrEmpty);
    mgrEmptyTitle->setObjectName(QStringLiteral("lyricsMgrEmptyTitle"));
    mgrEmptyTitle->setAlignment(Qt::AlignCenter);
    auto *mgrEmptyHint = new QLabel(
        QStringLiteral("在歌曲详情页点击「上传歌词」，歌词会复制到应用数据目录的歌词库中统一管理。"),
        m_lyricsMgrEmpty);
    mgrEmptyHint->setObjectName(QStringLiteral("lyricsMgrEmptyHint"));
    mgrEmptyHint->setAlignment(Qt::AlignCenter);
    mgrEmptyHint->setWordWrap(true);
    mgrEmptyLayout->addWidget(m_lyricsMgrEmptyIcon);
    mgrEmptyLayout->addWidget(mgrEmptyTitle);
    mgrEmptyLayout->addWidget(mgrEmptyHint);
    mgrLayout->addWidget(m_lyricsMgrEmpty, 1);
    m_content->addWidget(m_lyricsMgrView);

    mainLayout->addWidget(m_content, 1);
    shellLayout->addWidget(main, 1);

    m_toast = new QWidget(central);
    m_toast->setObjectName(QStringLiteral("toast"));
    m_toast->setMinimumSize(300, 96);
    m_toast->hide();
    auto *toastShadow = new QGraphicsDropShadowEffect(m_toast);
    toastShadow->setBlurRadius(28);
    toastShadow->setOffset(0, 8);
    toastShadow->setColor(QColor(0, 0, 0, 150));
    m_toast->setGraphicsEffect(toastShadow);
    auto *toastLayout = new QVBoxLayout(m_toast);
    toastLayout->setContentsMargins(22, 14, 18, 18);
    toastLayout->setSpacing(8);

    m_toastCountdown = new QLabel(m_toast);
    m_toastCountdown->setObjectName(QStringLiteral("toastCountdown"));
    m_toastCountdown->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_toastCountdown->setFixedWidth(34);
    m_toastClose = new QToolButton(m_toast);
    m_toastClose->setObjectName(QStringLiteral("toastClose"));
    m_toastClose->setText(QStringLiteral("×"));
    m_toastClose->setFixedSize(24, 24);
    m_toastClose->setCursor(Qt::PointingHandCursor);
    m_toastClose->setToolTip(QStringLiteral("关闭提示"));
    connect(m_toastClose, &QToolButton::clicked, this, [this] {
        m_toastTimer->stop();
        m_toast->hide();
    });
    auto *toastTop = new QHBoxLayout;
    toastTop->setContentsMargins(0, 0, 0, 0);
    toastTop->setSpacing(6);
    toastTop->addStretch(1);
    toastTop->addWidget(m_toastCountdown, 0, Qt::AlignRight | Qt::AlignVCenter);
    toastTop->addWidget(m_toastClose, 0, Qt::AlignRight | Qt::AlignVCenter);
    toastLayout->addLayout(toastTop);

    m_toastIcon = new QLabel(m_toast);
    m_toastIcon->setFixedSize(32, 32);
    m_toastIcon->setPixmap(Icons::icon(QStringLiteral("check"), QStringLiteral("#6ee7b7")).pixmap(32, 32));
    m_toastText = new QLabel(m_toast);
    m_toastText->setWordWrap(true);
    m_toastText->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    auto *toastMessage = new QHBoxLayout;
    toastMessage->setContentsMargins(0, 0, 0, 0);
    toastMessage->setSpacing(14);
    toastMessage->addWidget(m_toastIcon, 0, Qt::AlignVCenter);
    toastMessage->addWidget(m_toastText, 1, Qt::AlignVCenter);
    toastLayout->addLayout(toastMessage, 1);
    m_toastTimer = new QTimer(this);
    m_toastTimer->setInterval(1000);
    connect(m_toastTimer, &QTimer::timeout, this, [this] {
        // 用全局坐标与 toast 屏幕矩形比对，避免 Enter/Leave 在子控件间误判。
        const QRect toastScreen(m_toast->mapToGlobal(QPoint(0, 0)), m_toast->size());
        m_toastPaused = m_toast->isVisible() && toastScreen.contains(QCursor::pos());
        if (m_toastPaused) return;
        if (--m_toastSeconds > 0) {
            m_toastCountdown->setText(QStringLiteral("%1s").arg(m_toastSeconds));
            return;
        }
        m_toastTimer->stop();
        m_toast->hide();
    });

    syncTopArea();
    buildThemeMenu();
}

void MainWindow::applyStyle()
{
    setStyleSheet(Theme::styleSheet());
    updateStatusBadgeWidth();
    m_playBtn->setIconSize(QSize(20, 20));
    for (auto *b : {m_shuffleBtn, m_prevBtn, m_nextBtn, m_repeatBtn}) {
        b->setIconSize(QSize(16, 16));
    }
    m_muteBtn->setIconSize(QSize(16, 16));
    updateColumnWidths();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (m_titleBar && watched == m_titleBar) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (event->type() == QEvent::MouseButtonPress && mouse->button() == Qt::LeftButton) {
            m_titleDragging = true;
            m_titleDragPos = mouse->globalPosition().toPoint() - frameGeometry().topLeft();
            return true;
        }
        if (event->type() == QEvent::MouseMove && m_titleDragging) {
            move(mouse->globalPosition().toPoint() - m_titleDragPos);
            return true;
        }
        if (event->type() == QEvent::MouseButtonRelease) {
            m_titleDragging = false;
            return true;
        }
        if (event->type() == QEvent::MouseButtonDblClick) {
            toggleMaximize();
            return true;
        }
    }
    if (m_plList && watched == m_plList->viewport() && event->type() == QEvent::MouseButtonDblClick) {
        // 与 demo 一致：只把名称/图标区域的双击当作重命名，行尾按钮不触发
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        const QPoint pos = mouse->position().toPoint();
        QListWidgetItem *item = m_plList->itemAt(pos);
        if (item && item->data(KindRole).toInt() == SidebarPlaylist) {
            const QRect visual = m_plList->visualItemRect(item);
            const QRect nameHit(visual.left(), visual.top(), qMax(0, visual.width() - 58), visual.height());
            if (nameHit.contains(pos)) {
                renamePlaylist(item->data(IdRole).toString());
                return true;
            }
        }
    }
    if ((watched == m_table || (m_table && watched == m_table->viewport())) && event->type() == QEvent::Resize) {
        updateColumnWidths();
        if (updatePageSize()) refreshTable();
    } else if (m_lyricsTable && watched == m_lyricsTable->viewport() && event->type() == QEvent::Resize) {
        updateLyricsColumnWidths();
    } else if (m_table && watched == m_table->viewport() && event->type() == QEvent::MouseMove) {
        // 维护悬停行：行首播放按钮依赖它
        const QModelIndex hovered = m_table->indexAt(m_table->viewport()->mapFromGlobal(QCursor::pos()));
        const int row = hovered.isValid() ? hovered.row() : -1;
        if (row != m_hoverRow) {
            m_hoverRow = row;
            m_table->viewport()->update();
        }
    } else if (m_table && watched == m_table->viewport() && event->type() == QEvent::Leave) {
        if (m_hoverRow != -1) {
            m_hoverRow = -1;
            m_table->viewport()->update();
        }
    } else if (m_detailBody && watched == m_detailBody && event->type() == QEvent::Resize) {
        // 详情页左栏宽度按可用宽度比例变化，封面保持正方形（对应 Demo 的 clamp(280px,26vw,460px)）
        const int sideWidth = qBound(280, m_detailBody->width() * 34 / 100, 460);
        if (m_detailSide->width() == sideWidth) return QMainWindow::eventFilter(watched, event);
        m_detailSide->setFixedWidth(sideWidth);
        m_detailArt->setFixedSize(sideWidth, sideWidth);
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::ThemeChange) {
        onSystemSchemeChanged();
        return;
    }
    if (event->type() == QEvent::WindowStateChange && m_maximizeBtn) {
        m_maximizeBtn->setIcon(Icons::icon(
            isMaximized() ? QStringLiteral("win-restore") : QStringLiteral("win-maximize"),
            Theme::palette().textMuted.name()));
    }
}

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
    if (Platform::handleNativeEvent(this, eventType, message, result)) {
        return true;
    }
    return QMainWindow::nativeEvent(eventType, message, result);
}

void MainWindow::toggleMaximize()
{
    if (isMaximized()) {
        showNormal();
    } else {
        showMaximized();
    }
    if (m_maximizeBtn) {
        m_maximizeBtn->setIcon(Icons::icon(
            isMaximized() ? QStringLiteral("win-restore") : QStringLiteral("win-maximize"),
            Theme::palette().textMuted.name()));
    }
}

void MainWindow::updateColumnWidths()
{
    if (!m_table) return;
    QHeaderView *header = m_table->horizontalHeader();
    // 列宽之和按可视宽度分配：序号 60 / 时长 84 固定，目录列占约 38%，其余给歌曲名称
    const int available = m_table->viewport()->width();
    if (available <= 0) return;
    const int colNo = 60;
    const int colDuration = 84;
    const int colDir = qBound(220, int(available * 0.38), 560);
    const int colTitle = qMax(160, available - colNo - colDuration - colDir);

    if (header->sectionSize(0) != colNo) header->resizeSection(0, colNo);
    if (header->sectionSize(1) != colTitle) header->resizeSection(1, colTitle);
    if (header->sectionSize(2) != colDir) header->resizeSection(2, colDir);
    if (header->sectionSize(3) != colDuration) header->resizeSection(3, colDuration);
    updateLyricsColumnWidths();
}

void MainWindow::updateStatusBadgeWidth()
{
    if (!m_npState) return;
    const QString current = m_npState->text();
    m_npState->setText(QStringLiteral("● 正在播放"));
    m_npState->ensurePolished();
    m_npState->setFixedWidth(m_npState->sizeHint().width());
    m_npState->setText(current);
}

bool MainWindow::updatePageSize()
{
    if (!m_table) return false;
    const int available = m_table->viewport()->height();
    if (available <= 0) return false;
    // 按可视高度铺满列表：至少 12 首，最多 200 首避免极端大屏下生成过多行
    const int pageSize = qBound(12, available / kRowHeight, 200);
    if (pageSize == m_pageSize) return false;
    const int firstIndex = (m_page - 1) * m_pageSize;
    m_pageSize = pageSize;
    m_page = firstIndex / m_pageSize + 1;
    return true;
}

void MainWindow::loadLibrary()
{
    QJsonObject config;
    QString legacyDirFilter;
    if (AppStorage::loadConfig(config)) {
        m_volumeValue = config.value(QStringLiteral("volume")).toInt(70);
        m_lastVolume = m_volumeValue;
        m_shuffle = config.value(QStringLiteral("shuffle")).toBool(false);
        const QString repeat = config.value(QStringLiteral("repeat")).toString(QStringLiteral("all"));
        m_repeat = repeat == QStringLiteral("one") ? RepeatMode::One
                 : repeat == QStringLiteral("off") ? RepeatMode::Off
                                                   : RepeatMode::All;
        m_plFilter = config.value(QStringLiteral("plFilter")).toString();
        legacyDirFilter = config.value(QStringLiteral("dirFilter")).toString();
        loadThemeConfig(config);
        applyTheme();
    }
    m_volume->setValue(m_volumeValue);
    onVolumeChanged(m_volumeValue);

    m_playlists.clear();
    m_tracks.clear();
    bool migrated = false;
    AppStorage::loadLibrary(m_playlists, m_tracks, &migrated);

    // 过滤掉索引中已不存在的目录及其歌曲
    for (Playlist &playlist : m_playlists) {
        auto dirIt = playlist.dirs.begin();
        while (dirIt != playlist.dirs.end()) {
            if (!QFileInfo(dirIt->path).isDir()) {
                const QString playlistId = playlist.id;
                const QString dirId = dirIt->id;
                auto tracksIt = std::remove_if(m_tracks.begin(), m_tracks.end(), [&](const Track &t) {
                    return t.playlistId == playlistId && t.dirId == dirId;
                });
                m_tracks.erase(tracksIt, m_tracks.end());
                dirIt = playlist.dirs.erase(dirIt);
            } else {
                ++dirIt;
            }
        }
    }
    // 过滤已不存在的文件，以及不属于任何目录的孤立歌曲
    auto tracksIt = std::remove_if(m_tracks.begin(), m_tracks.end(), [&](const Track &t) {
        if (!t.filePath.isEmpty() && !QFileInfo(t.filePath).exists()) return true;
        for (const Playlist &playlist : m_playlists) {
            if (playlist.id != t.playlistId) continue;
            for (const MusicDir &dir : playlist.dirs) {
                if (dir.id == t.dirId) return false;
            }
        }
        return true;
    });
    m_tracks.erase(tracksIt, m_tracks.end());

    // 修复历史索引中异常的时长（早期公式多乘了 1000）
    for (Track &t : m_tracks) {
        if (t.durationMs > 24LL * 60 * 60 * 1000 && t.sizeMB > 0) {
            const QString suffix = t.format.toUpper();
            const double kbps = suffix == QStringLiteral("WAV") ? 1411 : (suffix == QStringLiteral("FLAC") ? 900 : 320);
            t.durationMs = static_cast<qint64>(t.sizeMB * 1024 * 1024 * 8 / kbps);
            if (t.durationMs > 24LL * 60 * 60 * 1000) {
                t.durationMs = 0;
            }
        }
    }

    if (!m_plFilter.isEmpty() && !playlistById(m_plFilter)) {
        m_plFilter.clear();
    }
    // 旧版配置按目录筛选：迁移后对应到该目录所在的播放列表
    if (m_plFilter.isEmpty() && !legacyDirFilter.isEmpty()) {
        for (const Playlist &playlist : m_playlists) {
            for (const MusicDir &dir : playlist.dirs) {
                if (dir.path == legacyDirFilter) {
                    m_plFilter = playlist.id;
                    break;
                }
            }
        }
    }

    m_currentIndex = -1;
    m_selectedIndex = -1;
    m_page = 1;
    refreshPlaylists();
    refreshTable();
    refreshPlayer();
    refreshDetail();

    if (migrated) {
        saveIndex();
    }
    saveConfig();
}

void MainWindow::loadThemeConfig(const QJsonObject &config)
{
    // 旧版 theme + accent 映射到固定模式的成套主题；与 demo 的 LEGACY_MAP 一致。
    static const QHash<QString, QString> kLegacyDark = {
        { QStringLiteral("purple"), QStringLiteral("dark-fuzi") },
        { QStringLiteral("blue"), QStringLiteral("dark-falan") },
        { QStringLiteral("cyan"), QStringLiteral("dark-tianqing") },
        { QStringLiteral("pink"), QStringLiteral("dark-fuzi") },
        { QStringLiteral("orange"), QStringLiteral("dark-tenghuang") },
        { QStringLiteral("green"), QStringLiteral("dark-lixiu") },
    };
    static const QHash<QString, QString> kLegacyLight = {
        { QStringLiteral("purple"), QStringLiteral("light-guzi") },
        { QStringLiteral("blue"), QStringLiteral("light-pulan") },
        { QStringLiteral("cyan"), QStringLiteral("light-songlv") },
        { QStringLiteral("pink"), QStringLiteral("light-huaran") },
        { QStringLiteral("orange"), QStringLiteral("light-jiangzi") },
        { QStringLiteral("green"), QStringLiteral("light-guanlv") },
    };

    Theme::ModeSetting setting = Theme::ModeSetting::System;
    QString darkId = Theme::defaultThemeId(Theme::Mode::Dark);
    QString lightId = Theme::defaultThemeId(Theme::Mode::Light);

    const bool hasV2 = config.contains(QStringLiteral("themeMode"))
                    || config.contains(QStringLiteral("themeDark"))
                    || config.contains(QStringLiteral("themeLight"));
    if (hasV2) {
        const QString mode = config.value(QStringLiteral("themeMode")).toString();
        if (mode == QStringLiteral("dark")) setting = Theme::ModeSetting::Dark;
        else if (mode == QStringLiteral("light")) setting = Theme::ModeSetting::Light;
        else setting = Theme::ModeSetting::System;

        const QString savedDark = config.value(QStringLiteral("themeDark")).toString();
        const QString savedLight = config.value(QStringLiteral("themeLight")).toString();
        if (Theme::isThemeId(savedDark, Theme::Mode::Dark)) darkId = savedDark;
        if (Theme::isThemeId(savedLight, Theme::Mode::Light)) lightId = savedLight;
    } else if (config.contains(QStringLiteral("theme")) || config.contains(QStringLiteral("accent"))) {
        const QString legacyTheme = config.value(QStringLiteral("theme")).toString(QStringLiteral("dark"));
        const QString accent = config.value(QStringLiteral("accent")).toString(QStringLiteral("purple"));
        setting = legacyTheme == QStringLiteral("light") ? Theme::ModeSetting::Light
                                                          : Theme::ModeSetting::Dark;
        darkId = kLegacyDark.value(accent, darkId);
        lightId = kLegacyLight.value(accent, lightId);
    }
    Theme::configure(setting, darkId, lightId);
}

void MainWindow::saveConfig()
{
    QJsonObject config;
    config[QStringLiteral("volume")] = m_volumeValue;
    config[QStringLiteral("shuffle")] = m_shuffle;
    config[QStringLiteral("repeat")] = m_repeat == RepeatMode::All ? QStringLiteral("all")
                                     : m_repeat == RepeatMode::One ? QStringLiteral("one")
                                                                   : QStringLiteral("off");
    config[QStringLiteral("plFilter")] = m_plFilter;
    const Theme::ModeSetting setting = Theme::currentModeSetting();
    config[QStringLiteral("themeMode")] = setting == Theme::ModeSetting::Dark ? QStringLiteral("dark")
                                        : setting == Theme::ModeSetting::Light ? QStringLiteral("light")
                                                                             : QStringLiteral("system");
    config[QStringLiteral("themeDark")] = Theme::darkThemeId();
    config[QStringLiteral("themeLight")] = Theme::lightThemeId();
    AppStorage::saveConfig(config);
}

bool MainWindow::saveIndex()
{
    return AppStorage::saveLibrary(m_playlists, m_tracks);
}

Playlist *MainWindow::playlistById(const QString &id)
{
    for (Playlist &playlist : m_playlists) {
        if (playlist.id == id) return &playlist;
    }
    return nullptr;
}

int MainWindow::countInPlaylist(const QString &id) const
{
    int count = 0;
    for (const Track &t : m_tracks) {
        if (t.playlistId == id) ++count;
    }
    return count;
}

QString MainWindow::askPlaylistName(const QString &currentName)
{
    const bool renaming = !currentName.isEmpty();
    // 模态期间压暗主窗口
    auto *overlay = new QWidget(centralWidget());
    overlay->setObjectName(QStringLiteral("modal"));
    overlay->setGeometry(centralWidget()->rect());
    overlay->show();
    overlay->raise();

    PromptDialog dialog(
        this,
        renaming ? QStringLiteral("重命名播放列表") : QStringLiteral("新建播放列表"),
        QStringLiteral("播放列表名称"),
        QStringLiteral("给播放列表设置一个名称，例如：国风音乐"),
        [this, currentName](const QString &name, QString *error) -> bool {
            if (name.isEmpty()) {
                *error = QStringLiteral("请输入播放列表名称");
                return false;
            }
            for (const Playlist &playlist : m_playlists) {
                if (playlist.name.compare(currentName, Qt::CaseInsensitive) == 0) {
                    continue;
                }
                if (playlist.name.compare(name, Qt::CaseInsensitive) == 0) {
                    *error = QStringLiteral("已存在同名播放列表");
                    return false;
                }
            }
            return true;
        });
    dialog.setConfirmText(renaming ? QStringLiteral("保存") : QStringLiteral("创建"));
    dialog.setInitialValue(currentName);

    QString result;
    if (dialog.exec() == QDialog::Accepted) {
        result = dialog.value();
    }
    overlay->deleteLater();
    return result;
}

void MainWindow::renamePlaylist(const QString &id)
{
    Playlist *playlist = playlistById(id);
    if (!playlist) return;
    const QString oldName = playlist->name;
    const QString newName = askPlaylistName(oldName);
    if (newName.isEmpty() || newName == oldName) return;

    playlist->name = newName;
    refreshPlaylists();
    refreshTable();
    refreshDetail();
    saveConfig();
    saveIndex();
    showToast(QStringLiteral("已重命名为「%1」").arg(newName));
}

bool MainWindow::confirmRemoval(const QString &title, const QString &message)
{
    // 模态期间压暗主窗口
    auto *overlay = new QWidget(centralWidget());
    overlay->setObjectName(QStringLiteral("modal"));
    overlay->setGeometry(centralWidget()->rect());
    overlay->show();
    overlay->raise();

    ConfirmDialog dialog(this, title, message, QStringLiteral("移除"));
    const bool accepted = dialog.exec() == QDialog::Accepted;
    overlay->deleteLater();
    return accepted;
}

int MainWindow::scanDirectory(const QString &playlistId, const QString &dirId, const QString &path)
{
    QStringList patterns;
    for (const QString &pattern : QString::fromLatin1(kAudioFilters).split(QLatin1Char(' '))) patterns << pattern;
    QStringList files;
    QDirIterator it(path, patterns, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) files << it.next();
    files.sort();

    for (const QString &file : files) {
        const QFileInfo info(file);
        Track t;
        t.id = QStringLiteral("%1|%2").arg(dirId, info.absoluteFilePath());
        t.title = info.completeBaseName();
        t.filePath = info.absoluteFilePath();
        t.dirPath = info.absolutePath();
        t.playlistId = playlistId;
        t.dirId = dirId;
        const QString suffix = info.suffix().toUpper();
        t.format = suffix;
        t.sampleRate = suffix == QStringLiteral("FLAC") ? QStringLiteral("48 kHz") : QStringLiteral("44.1 kHz");
        t.sizeMB = info.size() / 1024.0 / 1024.0;
        const qint64 parsed = m_player->parseDuration(t.filePath);
        if (parsed > 0) {
            t.durationMs = parsed;
        } else {
            const double kbps = suffix == QStringLiteral("WAV") ? 1411 : (suffix == QStringLiteral("FLAC") ? 900 : 320);
            t.durationMs = static_cast<qint64>(t.sizeMB * 1024 * 1024 * 8 / kbps);
        }
        t.added = info.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        const QMap<QString, QString> meta = m_player->parseMetadata(t.filePath);
        if (meta.contains(QStringLiteral("title"))) t.title = meta.value(QStringLiteral("title"));
        t.artist = meta.value(QStringLiteral("artist"), QStringLiteral("未知艺术家"));
        t.album = meta.value(QStringLiteral("album"), QStringLiteral("未知专辑"));
        t.genre = meta.value(QStringLiteral("genre"), QStringLiteral("未知流派"));
        t.year = meta.value(QStringLiteral("date"));
        t.hue = (m_tracks.size() * 37 + 250) % 360;
        m_tracks << t;
    }
    return files.size();
}

void MainWindow::addDirectoryToPlaylist(const QString &playlistId, const QString &dirPath)
{
    Playlist *playlist = playlistById(playlistId);
    if (!playlist) return;

    const QString path = QDir::cleanPath(dirPath);
    for (const MusicDir &dir : playlist->dirs) {
        if (dir.path.compare(path, Qt::CaseInsensitive) == 0) {
            showToast(QStringLiteral("该目录已在此播放列表中"));
            return;
        }
    }

    const QString dirId = newId("dir");
    const int added = scanDirectory(playlistId, dirId, path);
    if (added == 0) {
        showToast(QStringLiteral("该目录下没有找到音频文件"));
        return;
    }
    playlist->dirs.append({dirId, path});

    m_plFilter = playlistId;
    m_query.clear();
    m_search->clear();
    m_page = 1;
    refreshPlaylists();
    refreshTable();
    saveConfig();
    saveIndex();
    if (m_currentIndex < 0 && !m_tracks.isEmpty()) {
        playTrack(0);
    } else {
        refreshPlayer();
    }
    showToast(QStringLiteral("已添加目录，递归扫描到 %1 首歌曲").arg(added));
}

void MainWindow::removePlaylist(const QString &id)
{
    Playlist *playlist = playlistById(id);
    if (!playlist) return;
    const QString name = playlist->name;
    if (!confirmRemoval(
            QStringLiteral("移除播放列表"),
            QStringLiteral("确定要移除播放列表「%1」吗？\n其中索引的所有歌曲也会一并移除。").arg(name))) {
        return;
    }

    const QString currentId = m_currentIndex >= 0 && m_currentIndex < m_tracks.size() ? m_tracks.at(m_currentIndex).id : QString();
    m_playlists.erase(m_playlists.begin() + (playlist - m_playlists.data()));
    auto tracksIt = std::remove_if(m_tracks.begin(), m_tracks.end(), [&](const Track &t) { return t.playlistId == id; });
    m_tracks.erase(tracksIt, m_tracks.end());
    if (m_plFilter == id) m_plFilter.clear();
    fixCurrentAfterRemoval(currentId);
    fixSelectionAfterRemoval(currentId);
    m_page = 1;
    refreshPlaylists();
    refreshTable();
    refreshPlayer();
    saveConfig();
    saveIndex();
    showToast(QStringLiteral("已移除播放列表 %1").arg(name));
}

void MainWindow::removeDirectory(const QString &playlistId, const QString &dirId)
{
    Playlist *playlist = playlistById(playlistId);
    if (!playlist) return;
    auto dirIt = std::find_if(playlist->dirs.begin(), playlist->dirs.end(), [&](const MusicDir &d) { return d.id == dirId; });
    if (dirIt == playlist->dirs.end()) return;
    const QString path = dirIt->path;

    if (!confirmRemoval(
            QStringLiteral("移除目录"),
            QStringLiteral("确定要从播放列表「%1」中移除目录「%2」吗？\n该目录递归索引的歌曲会一并移除。").arg(playlist->name, path))) {
        return;
    }

    const QString currentId = m_currentIndex >= 0 && m_currentIndex < m_tracks.size() ? m_tracks.at(m_currentIndex).id : QString();
    playlist->dirs.erase(dirIt);
    auto tracksIt = std::remove_if(m_tracks.begin(), m_tracks.end(), [&](const Track &t) {
        return t.playlistId == playlistId && t.dirId == dirId;
    });
    m_tracks.erase(tracksIt, m_tracks.end());
    fixCurrentAfterRemoval(currentId);
    fixSelectionAfterRemoval(currentId);
    m_page = 1;
    refreshPlaylists();
    refreshTable();
    refreshPlayer();
    saveConfig();
    saveIndex();
    showToast(QStringLiteral("已移除目录 %1").arg(path));
}

void MainWindow::fixCurrentAfterRemoval(const QString &currentTrackId)
{
    if (currentTrackId.isEmpty() || m_currentIndex < 0) return;
    if (m_currentIndex < m_tracks.size() && m_tracks.at(m_currentIndex).id == currentTrackId) return;
    for (int i = 0; i < m_tracks.size(); ++i) {
        if (m_tracks.at(i).id == currentTrackId) {
            m_currentIndex = i;
            return;
        }
    }
    // 当前播放的歌曲被移除：停止播放并回到未选择状态
    m_player->stop();
    m_loadedPath.clear();
    m_playing = false;
    m_currentIndex = -1;
    m_demoPosition = 0;
}

void MainWindow::fixSelectionAfterRemoval(const QString &currentTrackId)
{
    if (currentTrackId.isEmpty() || m_selectedIndex < 0) return;
    if (m_selectedIndex < m_tracks.size() && m_tracks.at(m_selectedIndex).id == currentTrackId) {
        m_selectedIndex = -1;
        return;
    }
    for (int i = 0; i < m_tracks.size(); ++i) {
        if (m_tracks.at(i).id == currentTrackId) {
            m_selectedIndex = i;
            return;
        }
    }
    m_selectedIndex = -1;
}

QList<int> MainWindow::visibleIndexes() const
{
    QList<int> result;
    for (int i = 0; i < m_tracks.size(); ++i) {
        const Track &t = m_tracks.at(i);
        if (!m_plFilter.isEmpty() && t.playlistId != m_plFilter) continue;
        if (!m_query.isEmpty()) {
            const QString q = m_query.toLower();
            if (!t.title.toLower().contains(q) && !t.dirPath.toLower().contains(q)) continue;
        }
        result << i;
    }
    return result;
}

void MainWindow::refreshPlaylists()
{
    const int scroll = m_plList->verticalScrollBar()->value();
    m_plList->clear();
    m_plCountBadge->setText(QString::number(m_playlists.size()));

    auto addItem = [&](int kind, const QString &id, const QString &title, int count, int dirCount, bool active,
                       const QString &owner) {
        auto *item = new QListWidgetItem(m_plList);
        item->setData(KindRole, kind);
        item->setData(IdRole, id);
        item->setData(TitleRole, title);
        item->setData(CountRole, count);
        item->setData(DirCountRole, dirCount);
        item->setData(ActiveRole, active);
        item->setData(OwnerRole, owner);
    };

    // “全部歌曲”固定入口
    addItem(SidebarAll, QString(), QStringLiteral("全部歌曲"), m_tracks.size(), 0, m_plFilter.isEmpty(), QString());
    for (const Playlist &playlist : m_playlists) {
        const bool active = m_plFilter == playlist.id;
        addItem(SidebarPlaylist, playlist.id, playlist.name, countInPlaylist(playlist.id), playlist.dirs.size(), active, QString());
        if (!active) continue;
        // 选中的播放列表展开其目录，可逐个移除或继续添加
        for (const MusicDir &dir : playlist.dirs) {
            addItem(SidebarDir, dir.id, dir.path, 0, 0, false, playlist.id);
        }
        addItem(SidebarAddDir, playlist.id, QString(), 0, 0, false, playlist.id);
    }

    // 列表重建后滚动条范围要到下一轮布局才更新，延后恢复滚动位置
    QPointer<QListWidget> list = m_plList;
    QMetaObject::invokeMethod(m_plList, [list, scroll] { if (list) list->verticalScrollBar()->setValue(scroll); }, Qt::QueuedConnection);
    if (m_viewMode != UiViewMode::LyricsMgrView) {
        m_trackChip->setText(QStringLiteral("%1 首").arg(m_plFilter.isEmpty() ? m_tracks.size() : countInPlaylist(m_plFilter)));
    }
}

void MainWindow::refreshTable()
{
    updatePageSize();
    const QList<int> indexes = visibleIndexes();
    const int totalPages = qMax(1, (indexes.size() + m_pageSize - 1) / m_pageSize);
    if (m_page > totalPages) m_page = totalPages;
    const int start = (m_page - 1) * m_pageSize;
    const int count = qMin(m_pageSize, indexes.size() - start);

    m_table->setRowCount(count);
    for (int row = 0; row < count; ++row) {
        const int trackIndex = indexes.at(start + row);
        const Track &t = m_tracks.at(trackIndex);
        const bool selected = trackIndex == m_selectedIndex;  // 列表中被选中的行
        const bool playing = trackIndex == m_currentIndex && m_playing;  // 正在播放
        for (int col = 0; col < 4; ++col) {
            auto *item = new QTableWidgetItem;
            item->setData(Qt::UserRole, QVariant::fromValue(t));
            item->setData(Qt::UserRole + 1, selected);
            item->setData(Qt::UserRole + 2, playing);
            item->setData(Qt::UserRole + 4, trackIndex == m_currentIndex);  // 播放器面板当前显示的曲目
            // 记录该行在 m_tracks 中的下标；同一文件可被多个播放列表索引，不能靠 id 反查
            item->setData(Qt::UserRole + 3, trackIndex);
            m_table->setItem(row, col, item);
        }
        m_table->setRowHeight(row, kRowHeight);
    }

    const bool hasData = count > 0;
    m_table->setVisible(hasData);
    m_emptyState->setVisible(!hasData);
    if (!hasData) {
        // 空状态按场景区分：没有播放列表 / 选中的列表为空 / 搜索无结果
        const Playlist *playlist = m_plFilter.isEmpty() ? nullptr : playlistById(m_plFilter);
        bool showClear = true;
        if (m_playlists.isEmpty()) {
            m_emptyTitle->setText(QStringLiteral("还没有播放列表"));
            m_emptyHint->setText(QStringLiteral("点击左下角「新建播放列表」，再为它添加目录，音乐文件会递归索引进来。"));
            showClear = false;
        } else if (playlist && playlist->dirs.isEmpty()) {
            m_emptyTitle->setText(QStringLiteral("这个播放列表还是空的"));
            m_emptyHint->setText(QStringLiteral("点击左侧播放列表下方的「添加目录」，其中的音乐会递归索引到这里。"));
            showClear = false;
        } else {
            m_emptyTitle->setText(QStringLiteral("没有找到匹配的歌曲"));
            m_emptyHint->setText(QStringLiteral("换个关键词，或清除当前筛选。"));
        }
        m_clearBtn->setVisible(showClear);
    }
    m_pager->setVisible(!indexes.isEmpty());
    if (indexes.isEmpty()) {
        m_pagerInfo->clear();
    } else {
        m_pagerInfo->setText(QStringLiteral("显示 %1–%2 / 共 %3 首 · 每页 %4 首")
                                 .arg(start + 1).arg(start + count).arg(indexes.size()).arg(m_pageSize));
    }
    updateViewTitle();
    refreshPages(totalPages);
}

void MainWindow::updateViewTitle()
{
    if (m_viewMode == UiViewMode::LyricsMgrView) {
        m_viewTitle->setText(QStringLiteral("歌词管理"));
        m_trackChip->setText(QStringLiteral("%1 条").arg(m_lyricsEntries.size()));
        return;
    }
    if (m_viewMode == UiViewMode::LyricsView) {
        m_viewTitle->setText(QStringLiteral("歌词模式"));
        return;
    }
    if (m_viewMode == UiViewMode::DetailView) {
        m_viewTitle->setText(QStringLiteral("歌曲详情"));
        return;
    }
    const Playlist *playlist = m_plFilter.isEmpty() ? nullptr : playlistById(m_plFilter);
    m_viewTitle->setText(playlist ? playlist->name : QStringLiteral("全部歌曲"));
    // 从歌词管理返回列表时恢复歌曲数，避免沿用管理视图的“N 条”。
    m_trackChip->setText(QStringLiteral("%1 首").arg(m_plFilter.isEmpty() ? m_tracks.size() : countInPlaylist(m_plFilter)));
}

void MainWindow::refreshPages(int totalPages)
{
    while (m_pagesLayout->count()) {
        auto *item = m_pagesLayout->takeAt(0);
        delete item->widget();
        delete item;
    }
    auto makePage = [&](const QString &text, int page, bool enabled, bool active) {
        auto *btn = new QPushButton(text);
        btn->setObjectName(QStringLiteral("pageBtn"));
        btn->setEnabled(enabled);
        btn->setCheckable(active);
        btn->setChecked(active);
        connect(btn, &QPushButton::clicked, this, [this, page] { changePage(page); });
        m_pagesLayout->addWidget(btn);
    };
    auto makeEllipsis = [&] {
        auto *label = new QLabel(QStringLiteral("…"));
        label->setObjectName(QStringLiteral("pageEllipsis"));
        m_pagesLayout->addWidget(label);
    };

    // 页码过多时只保留首尾页和当前页附近，其余用省略号收敛
    QList<int> shown;
    if (totalPages <= 7) {
        for (int p = 1; p <= totalPages; ++p) shown << p;
    } else if (m_page <= 4) {
        shown << 1 << 2 << 3 << 4 << 5 << totalPages;
    } else if (m_page >= totalPages - 3) {
        shown << 1 << totalPages - 4 << totalPages - 3 << totalPages - 2 << totalPages - 1 << totalPages;
    } else {
        shown << 1 << m_page - 1 << m_page << m_page + 1 << totalPages;
    }

    makePage(QStringLiteral("‹"), m_page - 1, m_page > 1, false);
    int last = 0;
    for (int p : shown) {
        if (last && p - last > 1) makeEllipsis();
        makePage(QString::number(p), p, true, p == m_page);
        last = p;
    }
    makePage(QStringLiteral("›"), m_page + 1, m_page < totalPages, false);
}

void MainWindow::refreshPlayer()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) {
        m_npTitle->setText(QStringLiteral("未选择歌曲"));
        m_npTitle->setToolTip(QString());
        m_npDir->setText(QStringLiteral("—"));
        m_npFormat->setText(QStringLiteral("—"));
        m_npState->setText(QStringLiteral("● 未选择"));
        m_npArt->setShowPlayButton(false);
        m_detailArt->setShowPlayButton(false);
        m_seek->setValue(0);
        m_timeTotal->setText(QStringLiteral("00:00"));
        updatePlayIcon();
        refreshTransportButtons();
        return;
    }
    const Track &t = m_tracks.at(m_currentIndex);
    setElidedText(m_npTitle, t.title, 256, Qt::ElideRight);
    m_npTitle->setToolTip(t.title);
    setElidedText(m_npDir, t.dirPath, 80, Qt::ElideMiddle);
    m_npFormat->setText(t.format + QStringLiteral(" · ") + t.sampleRate);
    m_npArt->setHue(t.hue);
    m_detailArt->setHue(t.hue);
    m_seek->setRange(0, qMax(1, static_cast<int>(t.durationMs / 1000)));
    m_seek->setValue(static_cast<int>(m_demoPosition / 1000));
    m_timeCurrent->setText(formatTime(m_demoPosition));
    m_timeTotal->setText(formatTime(t.durationMs));
    // 选中未播放 → 待播放；暂停在原位置 → 已暂停
    const bool loaded = !t.filePath.isEmpty() && m_loadedPath == t.filePath;
    m_npState->setText(m_playing ? QStringLiteral("● 正在播放")
                                 : (loaded ? QStringLiteral("● 已暂停") : QStringLiteral("● 待播放")));
    m_npArt->setPlaying(m_playing);
    m_detailArt->setPlaying(m_playing);
    // 封面即播放按钮
    m_npArt->setShowPlayButton(true);
    m_detailArt->setShowPlayButton(true);
    updatePlayIcon();
    refreshTransportButtons();
    refreshDetail();
}

void MainWindow::updatePlayIcon()
{
    m_playBtn->setIcon(Icons::icon(m_playing ? QStringLiteral("pause") : QStringLiteral("play"),
                                   Theme::palette().accentOn.name()));
    m_playBtn->setToolTip(m_playing ? QStringLiteral("暂停（空格）") : QStringLiteral("播放（空格）"));
    const QString artTip = m_playing ? QStringLiteral("点击暂停") : QStringLiteral("点击播放");
    if (m_npArt) m_npArt->setToolTip(artTip);
    if (m_detailArt) m_detailArt->setToolTip(artTip);
}

void MainWindow::refreshTransportButtons()
{
    const Theme::Palette &p = Theme::palette();
    m_shuffleBtn->setChecked(m_shuffle);
    m_repeatBtn->setChecked(m_repeat != RepeatMode::Off);
    // 未选中用正常次级文字色，不再用 faded 色，避免看起来像禁用
    m_shuffleBtn->setIcon(Icons::icon(QStringLiteral("shuffle"), m_shuffle ? p.accentLight.name() : p.textSoft.name()));
    const QString repeatIcon = m_repeat == RepeatMode::One ? QStringLiteral("repeat-one")
                             : m_repeat == RepeatMode::Off ? QStringLiteral("repeat-off")
                                                           : QStringLiteral("repeat");
    m_repeatBtn->setIcon(Icons::icon(repeatIcon,
        m_repeat == RepeatMode::Off ? p.textSoft.name() : p.accentLight.name()));
    m_prevBtn->setIcon(Icons::icon(QStringLiteral("prev"), p.textPrimary.name()));
    m_nextBtn->setIcon(Icons::icon(QStringLiteral("next"), p.textPrimary.name()));

    const QString volIcon = m_volumeValue == 0 ? QStringLiteral("mute")
                          : (m_volumeValue < 45 ? QStringLiteral("volume-low") : QStringLiteral("volume"));
    m_muteBtn->setIcon(Icons::icon(volIcon, p.iconDefault.name()));

    m_shuffleBtn->setToolTip(m_shuffle ? QStringLiteral("随机播放：已开启") : QStringLiteral("随机播放：已关闭"));
    m_repeatBtn->setToolTip(m_repeat == RepeatMode::All ? QStringLiteral("循环方式：列表循环")
                          : m_repeat == RepeatMode::One ? QStringLiteral("循环方式：单曲循环")
                                                        : QStringLiteral("循环方式：不循环"));
    m_muteBtn->setToolTip(m_volumeValue == 0 ? QStringLiteral("取消静音") : QStringLiteral("静音"));
}

void MainWindow::applyTheme()
{
    applyStyle();
    refreshThemeIcons();
    for (QWidget *w : QApplication::allWidgets()) {
        w->update();
    }
    refreshPlayer();
    syncThemeMenu();
}

void MainWindow::refreshThemeIcons()
{
    const Theme::Palette &p = Theme::palette();
    m_addBtn->setIcon(Icons::icon(QStringLiteral("plus"), p.accentOn.name()));
    m_searchIcon->setPixmap(Icons::icon(QStringLiteral("search"), p.iconDefault.name()).pixmap(15, 15));
    m_emptyIcon->setPixmap(Icons::icon(QStringLiteral("search"), p.textFaint.name()).pixmap(34, 34));
    m_detailBtn->setIcon(Icons::icon(QStringLiteral("info"), p.iconDefault.name()));
    m_backBtn->setIcon(Icons::icon(QStringLiteral("left"), p.iconDefault.name()));
    m_lyricsModeBtn->setIcon(Icons::icon(QStringLiteral("music"), p.iconDefault.name()));
    m_backDetailBtn->setIcon(Icons::icon(QStringLiteral("left"), p.iconDefault.name()));
    m_uploadLyricsBtn->setIcon(Icons::icon(QStringLiteral("plus"), p.iconDefault.name()));
    m_lyricsMgrBtn->setIcon(Icons::icon(QStringLiteral("music"), p.iconDefault.name()));
    m_settingsBtn->setIcon(Icons::icon(QStringLiteral("gear"), p.iconDefault.name()));
    if (m_lyricsMgrEmptyIcon) {
        m_lyricsMgrEmptyIcon->setPixmap(Icons::icon(QStringLiteral("music"), p.textFaint.name()).pixmap(34, 34));
    }
    if (m_minimizeBtn) {
        m_minimizeBtn->setIcon(Icons::icon(QStringLiteral("win-minimize"), p.textMuted.name()));
    }
    if (m_maximizeBtn) {
        m_maximizeBtn->setIcon(Icons::icon(
            isMaximized() ? QStringLiteral("win-restore") : QStringLiteral("win-maximize"),
            p.textMuted.name()));
    }
    if (m_closeBtn) {
        m_closeBtn->setIcon(Icons::icon(QStringLiteral("close"), p.textMuted.name()));
    }
    refreshTransportButtons();
    updatePlayIcon();
}

void MainWindow::buildThemeMenu()
{
    // 单层菜单：顶部主题模式三选，下方仅展示当前生效组的主题（FR-T7）。
    m_themeMenu = new QMenu(m_settingsBtn);
    m_settingsBtn->setMenu(m_themeMenu);

    m_themeMenu->addSection(QStringLiteral("主题模式"));
    auto *modeGroup = new QActionGroup(m_themeMenu);
    const QList<QPair<Theme::ModeSetting, QString>> modes = {
        { Theme::ModeSetting::Dark, QStringLiteral("深色") },
        { Theme::ModeSetting::Light, QStringLiteral("浅色") },
        { Theme::ModeSetting::System, QStringLiteral("跟随系统") },
    };
    for (const auto &m : modes) {
        auto *act = new QAction(m.second, m_themeMenu);
        act->setCheckable(true);
        act->setData(static_cast<int>(m.first));
        modeGroup->addAction(act);
        m_themeMenu->addAction(act);
        connect(act, &QAction::triggered, this, [this, setting = m.first] {
            if (Theme::currentModeSetting() == setting) return;
            Theme::setModeSetting(setting);
            applyTheme();
            saveConfig();
            const QString label = setting == Theme::ModeSetting::Dark ? QStringLiteral("深色")
                                : setting == Theme::ModeSetting::Light ? QStringLiteral("浅色")
                                                                      : QStringLiteral("跟随系统");
            showToast(QStringLiteral("主题模式：%1").arg(label));
        });
        m_modeActions.append(act);
    }

    m_themeMenu->addSeparator();
    m_themeSectionAction = m_themeMenu->addSection(QString());
    m_themeActionGroup = new QActionGroup(m_themeMenu);
    m_themeActionGroup->setExclusive(true);
    for (const Theme::ThemeSpec &spec : Theme::themes()) {
        auto *act = new QAction(spec.name, m_themeMenu);
        act->setCheckable(true);
        act->setData(spec.id);
        act->setIcon(themeSwatchIcon(spec));
        m_themeActionGroup->addAction(act);
        m_themeMenu->addAction(act);
        connect(act, &QAction::triggered, this, [this, id = spec.id] {
            if (Theme::currentThemeId() == id) return;
            Theme::setThemeId(Theme::currentMode(), id);
            applyTheme();
            saveConfig();
            showToast(QStringLiteral("主题：%1").arg(Theme::currentThemeName()));
        });
        m_themeActions.append(act);
    }
    syncThemeMenu();
}

void MainWindow::syncThemeMenu()
{
    for (QAction *act : m_modeActions) {
        act->setChecked(act->data().toInt() == static_cast<int>(Theme::currentModeSetting()));
    }

    const Theme::Mode effective = Theme::currentMode();
    if (m_themeSectionAction) {
        m_themeSectionAction->setText(effective == Theme::Mode::Dark ? QStringLiteral("深色主题")
                                                                    : QStringLiteral("浅色主题"));
    }
    const QString currentId = Theme::currentThemeId();
    for (QAction *act : m_themeActions) {
        const Theme::ThemeSpec *spec = Theme::themeById(act->data().toString());
        const bool visible = spec && spec->mode == effective;
        act->setVisible(visible);
        act->setChecked(visible && act->data().toString() == currentId);
    }
}

void MainWindow::onSystemSchemeChanged()
{
    if (Theme::currentModeSetting() != Theme::ModeSetting::System) {
        return;
    }
    const QString previous = Theme::currentThemeId();
    Theme::setSystemDark(Theme::detectSystemDark());
    if (Theme::currentThemeId() == previous) {
        return;
    }
    applyTheme();
    showToast(QStringLiteral("已跟随系统切换主题：%1").arg(Theme::currentThemeName()));
}

void MainWindow::refreshDetail()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) return;
    const Track &t = m_tracks.at(m_currentIndex);
    m_detailTitle->setText(t.title);
    m_detailFile->setText(t.filePath.isEmpty() ? t.title + QStringLiteral(".") + t.format.toLower() : t.filePath);

    while (m_detailChips->layout()->count()) {
        auto *item = m_detailChips->layout()->takeAt(0);
        delete item->widget();
        delete item;
    }
    auto addChip = [&](const QString &text, bool accent) {
        auto *label = new QLabel(text, m_detailChips);
        label->setObjectName(accent ? QStringLiteral("tagAccent") : QStringLiteral("tag"));
        m_detailChips->layout()->addWidget(label);
    };
    const Playlist *playlist = playlistById(t.playlistId);
    const bool loaded = !t.filePath.isEmpty() && m_loadedPath == t.filePath;
    addChip(m_playing ? QStringLiteral("正在播放")
                      : (loaded ? QStringLiteral("已暂停") : QStringLiteral("待播放")), true);
    addChip(playlist ? playlist->name : QStringLiteral("—"), false);
    addChip(t.format, false);
    addChip(formatTime(t.durationMs), false);
    addChip(QStringLiteral("本地文件"), false);
    // 布局每次都会被清空重建，stretch 需要在填充后补回，否则标签会被均分拉伸
    static_cast<QBoxLayout *>(m_detailChips->layout())->addStretch(1);

    while (m_detailFacts->layout()->count()) {
        auto *item = m_detailFacts->layout()->takeAt(0);
        delete item->widget();
        delete item;
    }
    // 左栏文件信息：标签在上、值在下，两列网格
    auto addFact = [&](int row, int col, const QString &label, const QString &value) {
        auto *cell = new QWidget(m_detailFacts);
        auto *box = new QVBoxLayout(cell);
        box->setContentsMargins(0, 0, 0, 0);
        box->setSpacing(3);
        auto *l = new QLabel(label, cell);
        l->setObjectName(QStringLiteral("factLabel"));
        auto *v = new QLabel(value, cell);
        v->setObjectName(QStringLiteral("factValue"));
        v->setWordWrap(true);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        box->addWidget(l);
        box->addWidget(v);
        auto *grid = static_cast<QGridLayout *>(m_detailFacts->layout());
        grid->addWidget(cell, row, col);
    };
    addFact(0, 0, QStringLiteral("所在目录"), t.dirPath);
    addFact(0, 1, QStringLiteral("播放列表"), playlist ? playlist->name : QStringLiteral("—"));
    addFact(1, 0, QStringLiteral("文件大小"), QStringLiteral("%1 MB").arg(t.sizeMB, 0, 'f', 1));
    addFact(1, 1, QStringLiteral("采样率"), t.sampleRate);
    addFact(2, 0, QStringLiteral("添加时间"), t.added);

    while (m_detailMeta->layout()->count()) {
        auto *item = m_detailMeta->layout()->takeAt(0);
        delete item->widget();
        delete item;
    }
    // 右栏曲目标签信息（来自文件元数据，Demo 演示数据中没有这部分）
    auto addMeta = [&](int row, int col, const QString &label, const QString &value) {
        auto *cell = new QWidget(m_detailMeta);
        auto *box = new QVBoxLayout(cell);
        box->setContentsMargins(0, 0, 0, 0);
        box->setSpacing(3);
        auto *l = new QLabel(label, cell);
        l->setObjectName(QStringLiteral("factLabel"));
        auto *v = new QLabel(value, cell);
        v->setObjectName(QStringLiteral("factValue"));
        v->setWordWrap(true);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        box->addWidget(l);
        box->addWidget(v);
        auto *grid = static_cast<QGridLayout *>(m_detailMeta->layout());
        grid->addWidget(cell, row, col);
    };
    addMeta(0, 0, QStringLiteral("艺术家"), t.artist.isEmpty() ? QStringLiteral("未知艺术家") : t.artist);
    addMeta(0, 1, QStringLiteral("专辑"), t.album.isEmpty() ? QStringLiteral("未知专辑") : t.album);
    addMeta(1, 0, QStringLiteral("流派"), t.genre.isEmpty() ? QStringLiteral("未知流派") : t.genre);
    addMeta(1, 1, QStringLiteral("年份"), t.year.isEmpty() ? QStringLiteral("未知") : t.year);

    m_lyrics->clear();
    m_lyrics->setProperty("lastHighlightedRow", -1);
    const QList<LyricLine> lines = parseLyrics(t);
    if (lines.isEmpty()) {
        auto *item = new QListWidgetItem(QStringLiteral("未获取到歌词"));
        item->setForeground(Theme::palette().textFaint);
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
        m_lyrics->addItem(item);
    } else {
        for (const LyricLine &line : lines) {
            auto *item = new QListWidgetItem(line.text);
            item->setData(Qt::UserRole, line.timeMs);
            m_lyrics->addItem(item);
        }
    }
    refreshLyricsStage();
}

void MainWindow::refreshLyricsStage()
{
    if (!m_lyricsStageLines) return;
    m_lyricsStageLines->clear();
    m_lyricsStageLines->setProperty("lastHighlightedRow", -1);
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) return;
    const Track &t = m_tracks.at(m_currentIndex);
    const QList<LyricLine> lines = parseLyrics(t);
    if (lines.isEmpty()) {
        auto *item = new QListWidgetItem(QStringLiteral("未获取到歌词"));
        item->setTextAlignment(Qt::AlignCenter);
        item->setForeground(Theme::palette().textFaint);
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
        m_lyricsStageLines->addItem(item);
        return;
    }
    for (const LyricLine &line : lines) {
        auto *item = new QListWidgetItem(line.text);
        item->setData(Qt::UserRole, line.timeMs);
        item->setTextAlignment(Qt::AlignCenter);
        m_lyricsStageLines->addItem(item);
    }
    updateLyrics();
}

void MainWindow::updateLyrics()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) return;
    const bool demoTrack = m_tracks.at(m_currentIndex).filePath.isEmpty();
    const qint64 pos = demoTrack ? m_demoPosition : m_player->position();
    const Theme::Palette &p = Theme::palette();

    auto apply = [&](QListWidget *list, bool stage) {
        if (!list || list->count() == 0 || !list->item(0)->data(Qt::UserRole).isValid()) return;
        int current = 0;
        for (int i = 0; i < list->count(); ++i) {
            if (pos + 400 >= list->item(i)->data(Qt::UserRole).toLongLong()) current = i;
        }
        for (int i = 0; i < list->count(); ++i) {
            auto *item = list->item(i);
            item->setForeground(i == current ? p.textBright : p.textFaint);
            QFont f = item->font();
            f.setBold(i == current);
            if (stage) f.setPixelSize(i == current ? 26 : 20);
            item->setFont(f);
        }
        // 高亮行变化时才滚动：详情页用 EnsureVisible 减少晃动，歌词模式居中展示。
        const int lastRow = list->property("lastHighlightedRow").toInt();
        if (current != lastRow && current < list->count()) {
            list->setProperty("lastHighlightedRow", current);
            list->scrollToItem(list->item(current), stage ? QAbstractItemView::PositionAtCenter
                                                          : QAbstractItemView::EnsureVisible);
        }
    };

    apply(m_lyrics, false);
    apply(m_lyricsStageLines, true);
}

void MainWindow::playTrack(int index)
{
    if (index < 0 || index >= m_tracks.size()) return;
    m_currentIndex = index;
    m_selectedIndex = index;   // 播放的那首同时也是列表中的选中项
    m_demoPosition = 0;
    m_seek->setValue(0);
    const Track &t = m_tracks.at(index);
    m_playing = true;
    if (t.filePath.isEmpty()) {
        m_player->stop();
        m_loadedPath.clear();
    } else {
        m_player->setVolume(m_volumeValue);
        m_player->playFile(t.filePath);
        m_loadedPath = t.filePath;
    }
    refreshPlayer();
    refreshTable();
}

void MainWindow::selectTrack(int index)
{
    if (index < 0 || index >= m_tracks.size()) return;
    m_selectedIndex = index;
    // 选中只是选中：不打断正在播放的声音，也不抢走播放器面板
    if (m_currentIndex < 0 || m_loadedPath.isEmpty()) {
        // 还没有任何已载入的曲目（首次点击）：面板预览这一首，等待用户点播放
        m_currentIndex = index;
        m_demoPosition = 0;
        m_seek->setValue(0);
        m_timeCurrent->setText(formatTime(0));
        refreshPlayer();
    }
    refreshTable();
}

void MainWindow::togglePlay()
{
    // 播放 / 暂停：作用于面板当前显示的曲目；面板没有内容时播放用户选中的那首
    int target = m_currentIndex;
    if (target < 0 || target >= m_tracks.size()) {
        target = m_selectedIndex;
    }
    if (target < 0 || target >= m_tracks.size()) {
        if (!m_tracks.isEmpty()) {
            playTrack(0);
        }
        return;
    }
    const Track &t = m_tracks.at(target);
    if (t.filePath.isEmpty()) {
        m_playing = !m_playing;
    } else if (m_playing) {
        m_player->pause();
        m_playing = false;
    } else if (m_loadedPath == t.filePath) {
        // 同一首曲子只是暂停过：接着播
        m_player->play();
        m_playing = true;
    } else {
        // 换了一首：从头播放
        playTrack(target);
        return;
    }
    refreshPlayer();
    refreshTable();
}

void MainWindow::playNext()
{
    if (m_tracks.isEmpty()) return;
    if (m_repeat == RepeatMode::One && !m_shuffle && m_currentIndex >= 0 && m_currentIndex < m_tracks.size()) {
        m_demoPosition = 0;
        if (!m_tracks.at(m_currentIndex).filePath.isEmpty()) m_player->setPosition(0);
        refreshPlayer();
        return;
    }
    const QList<int> indexes = visibleIndexes();
    if (indexes.isEmpty()) return;
    int pos = indexes.indexOf(m_currentIndex);
    int next = m_shuffle ? (std::rand() % indexes.size()) : (pos + 1) % indexes.size();
    if (pos < 0) next = 0;
    playTrack(indexes.at(next));
}

void MainWindow::playPrevious()
{
    if (m_tracks.isEmpty()) return;
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) {
        playTrack(0);
        return;
    }
    const bool demoTrack = m_tracks.at(m_currentIndex).filePath.isEmpty();
    const qint64 currentPos = demoTrack ? m_demoPosition : m_player->position();
    if (currentPos > 3000) {
        m_demoPosition = 0;
        if (!demoTrack) m_player->setPosition(0);
        refreshPlayer();
        return;
    }
    const QList<int> indexes = visibleIndexes();
    if (indexes.isEmpty()) return;
    int pos = indexes.indexOf(m_currentIndex);
    int prev = m_shuffle ? (std::rand() % indexes.size()) : (pos <= 0 ? indexes.size() - 1 : pos - 1);
    if (pos < 0) prev = 0;
    playTrack(indexes.at(prev));
}

void MainWindow::onEndReached()
{
    const QList<int> indexes = visibleIndexes();
    if (m_repeat == RepeatMode::Off && !indexes.isEmpty() && m_currentIndex == indexes.last()) {
        m_playing = false;
        refreshPlayer();
        refreshTable();
        return;
    }
    playNext();
}

void MainWindow::updatePosition()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) return;
    const Track &t = m_tracks.at(m_currentIndex);
    const bool demoTrack = t.filePath.isEmpty();
    if (!demoTrack && !m_playing) {
        return;
    }
    qint64 position = demoTrack ? m_demoPosition : m_player->position();
    qint64 duration = !demoTrack && m_player->length() > 0 ? m_player->length() : t.durationMs;

    if (!demoTrack && duration > 0 && qAbs(duration - t.durationMs) > 500) {
        m_tracks[m_currentIndex].durationMs = duration;
        m_seek->setRange(0, qMax(1, static_cast<int>(duration / 1000)));
        refreshDetail();
        saveIndex();
    }

    if (m_playing) {
        if (demoTrack) {
            position += 250;
            m_demoPosition = qMin(position, duration);
            if (position >= duration) {
                onEndReached();
                return;
            }
        } else {
            m_demoPosition = position;
        }
        m_seek->setValue(static_cast<int>(position / 1000));
        m_timeCurrent->setText(formatTime(position));
        m_timeTotal->setText(formatTime(duration));
        updateLyrics();
        m_table->viewport()->update();
    }
}

void MainWindow::onSeekStarted()
{
    m_seeking = true;
}

void MainWindow::onSeekReleased()
{
    if (!m_seeking) return;
    m_seeking = false;
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) return;
    const Track &t = m_tracks.at(m_currentIndex);
    const qint64 position = static_cast<qint64>(m_seek->value()) * 1000;
    m_demoPosition = position;
    if (!t.filePath.isEmpty()) m_player->setPosition(position);
    m_timeCurrent->setText(formatTime(position));
}

void MainWindow::onVolumeChanged(int value)
{
    m_volumeValue = value;
    if (value > 0) m_lastVolume = value;
    m_player->setVolume(value);
    refreshTransportButtons();
    saveConfig();
}

void MainWindow::toggleMute()
{
    if (m_volumeValue == 0) {
        m_volumeValue = m_lastVolume > 0 ? m_lastVolume : 60;
    } else {
        m_lastVolume = m_volumeValue;
        m_volumeValue = 0;
    }
    m_volume->setValue(m_volumeValue);
    onVolumeChanged(m_volumeValue);
}

void MainWindow::toggleShuffle()
{
    m_shuffle = !m_shuffle;
    refreshPlayer();
    saveConfig();
    showToast(m_shuffle ? QStringLiteral("已开启随机播放") : QStringLiteral("已关闭随机播放"));
}

void MainWindow::cycleRepeat()
{
    m_repeat = m_repeat == RepeatMode::All ? RepeatMode::One : (m_repeat == RepeatMode::One ? RepeatMode::Off : RepeatMode::All);
    refreshPlayer();
    saveConfig();
    showToast(m_repeat == RepeatMode::All ? QStringLiteral("列表循环")
                                          : (m_repeat == RepeatMode::One ? QStringLiteral("单曲循环") : QStringLiteral("不循环")));
}

void MainWindow::onPlaylistClicked(QListWidgetItem *item)
{
    if (!item) return;
    const int kind = item->data(KindRole).toInt();
    const QString id = item->data(IdRole).toString();

    // 行内操作：铅笔重命名 / “×”移除（命中区域与 PlaylistDelegate 绘制一致）
    const QPoint pos = m_plList->viewport()->mapFromGlobal(QCursor::pos());
    const int action = PlaylistDelegate::actionAt(m_plList->visualItemRect(item), kind, pos);
    if (action == SidebarActionRename) {
        renamePlaylist(id);
        return;
    }
    if (action == SidebarActionRemove) {
        if (kind == SidebarPlaylist) {
            removePlaylist(id);
        } else {
            removeDirectory(item->data(OwnerRole).toString(), id);
        }
        return;
    }

    if (kind == SidebarAddDir) {
        addDirectory();
        return;
    }
    if (kind == SidebarDir) return;
    if (kind == SidebarAll) {
        m_plFilter.clear();
    } else if (kind == SidebarPlaylist) {
        m_plFilter = id;
    } else {
        return;
    }
    m_page = 1;
    refreshPlaylists();
    refreshTable();
    saveConfig();
}

void MainWindow::createPlaylist()
{
    const QString name = askPlaylistName();
    if (name.isEmpty()) return;

    Playlist playlist;
    playlist.id = newId("pl");
    playlist.name = name;
    m_playlists.append(playlist);

    m_plFilter = playlist.id;
    m_query.clear();
    m_search->clear();
    m_page = 1;
    refreshPlaylists();
    refreshTable();
    saveConfig();
    saveIndex();
    showToast(QStringLiteral("已创建播放列表「%1」，添加目录即可索引音乐").arg(name));
}

void MainWindow::addDirectory()
{
    if (m_plFilter.isEmpty()) {
        showToast(QStringLiteral("请先在左侧选择一个播放列表，或新建播放列表"));
        return;
    }
    Playlist *playlist = playlistById(m_plFilter);
    if (!playlist) return;

    const QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("添加目录到「%1」").arg(playlist->name), QDir::homePath());
    if (dir.isEmpty()) return;
    addDirectoryToPlaylist(playlist->id, dir);
}

void MainWindow::onTableClicked(int row, int column)
{
    if (row < 0 || row >= m_table->rowCount()) return;
    QTableWidgetItem *first = m_table->item(row, 0);
    if (!first) return;
    bool ok = false;
    const int index = first->data(Qt::UserRole + 3).toInt(&ok);
    if (!ok || index < 0 || index >= m_tracks.size()) return;

    // 行首的播放按钮：只有点它才会播放
    if (column == 0) {
        const QPoint pos = m_table->viewport()->mapFromGlobal(QCursor::pos());
        if (TrackDelegate::playHitRect(m_table->visualItemRect(first)).contains(pos)) {
            playTrack(index);
            return;
        }
    }
    // 其它位置：只做选中，不自动播放
    selectTrack(index);
}

void MainWindow::onTableDoubleClicked(int row, int column)
{
    if (column == 0) {
        return; // 行首播放按钮已由单击处理
    }
    if (row < 0 || row >= m_table->rowCount()) return;
    QTableWidgetItem *first = m_table->item(row, 0);
    if (!first) return;
    bool ok = false;
    const int index = first->data(Qt::UserRole + 3).toInt(&ok);
    if (ok && index >= 0 && index < m_tracks.size()) playTrack(index);
}

void MainWindow::onSearchChanged(const QString &text)
{
    m_query = text;
    m_page = 1;
    refreshTable();
}

void MainWindow::setDetailToggle(bool on)
{
    m_detailBtn->setChecked(on);
    m_detailBtn->setText(on ? QStringLiteral("列表") : QStringLiteral("详情"));
    m_detailBtn->setToolTip(on ? QStringLiteral("返回歌曲列表") : QStringLiteral("查看歌曲详情"));
}

void MainWindow::syncTopArea()
{
    const bool listMode = m_viewMode == UiViewMode::ListView;
    const bool mgrMode = m_viewMode == UiViewMode::LyricsMgrView;
    const bool lyricsMode = m_viewMode == UiViewMode::LyricsView;
    // 管理视图复用顶栏展示标题与条数，但搜索是歌曲列表的内聚功能，不在此显示。
    if (m_topbar) m_topbar->setVisible(listMode || mgrMode);
    if (m_searchBox) m_searchBox->setVisible(!mgrMode);
    if (m_contextBar) m_contextBar->setVisible(!listMode && !mgrMode);
    if (listMode || mgrMode) return;
    if (m_contextCrumb) {
        m_contextCrumb->setText(lyricsMode
            ? QStringLiteral("歌曲列表 / 歌曲详情 / <b>歌词模式</b>")
            : QStringLiteral("歌曲列表 / <b>歌曲详情</b>"));
    }
    if (m_backBtn) m_backBtn->setVisible(!lyricsMode);
    if (m_lyricsModeBtn) m_lyricsModeBtn->setVisible(!lyricsMode);
    if (m_backDetailBtn) m_backDetailBtn->setVisible(lyricsMode);
}

void MainWindow::toggleDetail()
{
    if (m_viewMode == UiViewMode::ListView && m_currentIndex >= 0) {
        showDetail();
    } else {
        showList();
    }
}

void MainWindow::showDetail()
{
    m_viewMode = UiViewMode::DetailView;
    m_content->setCurrentIndex(DetailPage);
    syncTopArea();
    setDetailToggle(true);
    updateViewTitle();
    refreshDetail();
}

void MainWindow::showLyrics()
{
    m_viewMode = UiViewMode::LyricsView;
    m_content->setCurrentIndex(LyricsPage);
    syncTopArea();
    setDetailToggle(true);
    updateViewTitle();
    refreshLyricsStage();
}

void MainWindow::showList()
{
    m_viewMode = UiViewMode::ListView;
    m_content->setCurrentIndex(ListPage);
    syncTopArea();
    setDetailToggle(false);
    updateViewTitle();
}

void MainWindow::showLyricsMgr()
{
    m_viewMode = UiViewMode::LyricsMgrView;
    m_content->setCurrentIndex(LyricsMgrPage);
    syncTopArea();
    setDetailToggle(false);
    refreshLyricsMgr();
}

void MainWindow::focusSearch()
{
    if (m_viewMode != UiViewMode::ListView) showList();
    if (m_search) m_search->setFocus();
}

void MainWindow::changePage(int page)
{
    m_page = qMax(1, page);
    refreshTable();
}

void MainWindow::uploadLyrics()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_tracks.size()) {
        showToast(QStringLiteral("请先选择一首歌曲"));
        return;
    }
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择歌词文件"),
        QFileInfo(m_tracks.at(m_currentIndex).filePath).absolutePath(),
        QStringLiteral("歌词文件 (*.lrc *.txt);;所有文件 (*)"));
    if (path.isEmpty()) {
        return;
    }

    const QString title = m_tracks.at(m_currentIndex).title;
    QString newPath;
    QString error;
    // LYM-2 / LYM-10：只读用户原文件，失败时不触碰曲目现有 lyricsPath。
    if (!AppStorage::copyLyricsIntoLibrary(path, title, &newPath, &error)) {
        showToast(QStringLiteral("歌词上传失败：%1（原歌词状态不变）").arg(error));
        return;
    }

    const QString oldPath = m_tracks.at(m_currentIndex).lyricsPath;
    m_tracks[m_currentIndex].lyricsPath = newPath;
    // LYM-9：先落盘副本，再写索引；索引写失败则回滚并清掉新副本。
    if (!saveIndex()) {
        m_tracks[m_currentIndex].lyricsPath = oldPath;
        QString cleanupError;
        AppStorage::removeLyricsFromLibrary(newPath, &cleanupError);
        showToast(QStringLiteral("歌词上传失败：索引保存失败（原歌词状态不变）"));
        return;
    }

    // LYM-5：索引已不再引用旧副本后再清理；共享引用时不删文件，避免影响其它曲目。
    bool oldShared = false;
    if (!oldPath.isEmpty()) {
        const QString oldKey = QFileInfo(oldPath).absoluteFilePath();
        for (int i = 0; i < m_tracks.size(); ++i) {
            if (i == m_currentIndex) continue;
            if (QFileInfo(m_tracks.at(i).lyricsPath).absoluteFilePath() == oldKey) {
                oldShared = true;
                break;
            }
        }
    }
    bool cleanupFailed = false;
    if (!oldShared && AppStorage::isLyricsInLibrary(oldPath) && oldPath != newPath) {
        QString cleanupError;
        cleanupFailed = !AppStorage::removeLyricsFromLibrary(oldPath, &cleanupError);
    }

    refreshDetail();
    refreshLyricsStage();
    refreshLyricsMgr();
    showToast(cleanupFailed
                  ? QStringLiteral("已为《%1》上传歌词，但旧副本清理失败，可在歌词管理中删除").arg(title)
                  : QStringLiteral("已为《%1》上传歌词，歌词已存入歌词库").arg(title));
}

QList<MainWindow::LyricsEntry> MainWindow::collectLyricsEntries() const
{
    QList<LyricsEntry> entries;
    QHash<QString, int> indexByPath;
    auto addEntry = [&](const QString &path, const QString &title, bool linked) {
        if (!AppStorage::isLyricsInLibrary(path)) return;
        const QString key = QFileInfo(path).absoluteFilePath();
        const auto found = indexByPath.constFind(key);
        if (found != indexByPath.constEnd()) {
            LyricsEntry &existing = entries[found.value()];
            if (linked) {
                existing.linked = true;
                if (existing.songTitle.isEmpty()) existing.songTitle = title;
            }
            return;
        }
        LyricsEntry entry;
        entry.path = key;
        entry.songTitle = title;
        entry.linked = linked;
        entry.added = QFileInfo(key).lastModified();
        indexByPath.insert(key, entries.size());
        entries.append(entry);
    };

    // 索引引用优先确定歌曲名；再扫描歌词库补齐曲目已移除后的孤儿文件。
    for (const Track &track : m_tracks) {
        addEntry(track.lyricsPath, track.title, true);
    }
    for (const QString &path : AppStorage::libraryLyricsFiles()) {
        addEntry(path, lyricsTitleFromLibraryFile(path), false);
    }
    std::sort(entries.begin(), entries.end(), [](const LyricsEntry &a, const LyricsEntry &b) {
        if (a.added != b.added) return a.added > b.added;
        return a.songTitle < b.songTitle;
    });
    return entries;
}

void MainWindow::updateLyricsColumnWidths()
{
    if (!m_lyricsTable) return;
    QHeaderView *header = m_lyricsTable->horizontalHeader();
    const int available = m_lyricsTable->viewport()->width();
    if (available <= 0) return;
    const int colNo = 56;
    const int colTime = 96;
    const int colOp = 72;
    const int rest = qMax(0, available - colNo - colTime - colOp);
    int colFile = qBound(120, rest * 35 / 100, 260);
    if (rest < 280) {
        colFile = qMax(80, rest / 2);
    }
    const int colTitle = qMax(80, rest - colFile);
    header->resizeSection(0, colNo);
    header->resizeSection(1, colTitle);
    header->resizeSection(2, colFile);
    header->resizeSection(3, colTime);
    header->resizeSection(4, colOp);

    // 列宽变化后按完整路径重新省略，避免管理视图出现横向滚动条。
    QFontMetrics fm(m_lyricsTable->font());
    const int textWidth = qMax(60, colFile - 20);
    for (int row = 0; row < m_lyricsTable->rowCount(); ++row) {
        QTableWidgetItem *item = m_lyricsTable->item(row, 2);
        if (!item || item->toolTip().isEmpty()) continue;
        item->setText(fm.elidedText(item->toolTip(), Qt::ElideMiddle, textWidth));
    }
}

void MainWindow::refreshLyricsMgr()
{
    m_lyricsEntries = collectLyricsEntries();
    updateViewTitle();
    const bool hasLyrics = !m_lyricsEntries.isEmpty();
    m_lyricsTable->setVisible(hasLyrics);
    m_lyricsMgrEmpty->setVisible(!hasLyrics);
    if (!hasLyrics) {
        m_lyricsTable->setRowCount(0);
        return;
    }

    m_lyricsTable->setRowCount(m_lyricsEntries.size());
    updateLyricsColumnWidths();
    QFontMetrics fm(m_lyricsTable->font());
    const int fileWidth = qMax(60, m_lyricsTable->horizontalHeader()->sectionSize(2) - 20);
    for (int row = 0; row < m_lyricsEntries.size(); ++row) {
        const LyricsEntry &entry = m_lyricsEntries.at(row);
        auto *no = new QTableWidgetItem(QStringLiteral("%1").arg(row + 1, 2, 10, QLatin1Char('0')));
        no->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        auto *song = new QTableWidgetItem(entry.songTitle + QStringLiteral("\n") +
                                          (entry.linked ? QStringLiteral("已关联曲目") : QStringLiteral("曲目已移除")));
        song->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        song->setToolTip(entry.songTitle);
        auto *file = new QTableWidgetItem(fm.elidedText(entry.path, Qt::ElideMiddle, fileWidth));
        file->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        file->setToolTip(entry.path);
        auto *time = new QTableWidgetItem(entry.added.isValid()
                                              ? entry.added.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                                              : QStringLiteral("—"));
        time->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto *del = new QPushButton(QStringLiteral("删除"));
        del->setObjectName(QStringLiteral("lyricsDelBtn"));
        del->setCursor(Qt::PointingHandCursor);
        del->setToolTip(QStringLiteral("删除《%1》的歌词").arg(entry.songTitle));
        connect(del, &QPushButton::clicked, this, [this, path = entry.path] { removeLyricsEntry(path); });

        m_lyricsTable->setItem(row, 0, no);
        m_lyricsTable->setItem(row, 1, song);
        m_lyricsTable->setItem(row, 2, file);
        m_lyricsTable->setItem(row, 3, time);
        m_lyricsTable->setCellWidget(row, 4, del);
        m_lyricsTable->setRowHeight(row, 46);
    }
}

void MainWindow::removeLyricsEntry(const QString &path)
{
    const QString key = QFileInfo(path).absoluteFilePath();
    QList<int> refs;
    for (int i = 0; i < m_tracks.size(); ++i) {
        if (QFileInfo(m_tracks.at(i).lyricsPath).absoluteFilePath() == key) {
            refs << i;
        }
    }

    // LYM-6：共享同一副本时只解除当前曲目的引用，文件保留给其它曲目。
    if (refs.size() > 1) {
        const int target = refs.contains(m_currentIndex) ? m_currentIndex : refs.first();
        const QString songTitle = m_tracks.at(target).title;
        m_tracks[target].lyricsPath.clear();
        if (!saveIndex()) {
            m_tracks[target].lyricsPath = key;
            showToast(QStringLiteral("删除失败：索引保存失败"));
            return;
        }
        refreshDetail();
        refreshLyricsStage();
        refreshLyricsMgr();
        showToast(QStringLiteral("已解除《%1》的歌词关联，该副本仍被其他曲目使用").arg(songTitle));
        return;
    }

    const int target = refs.isEmpty() ? -1 : refs.first();
    const QString oldPath = target >= 0 ? m_tracks.at(target).lyricsPath : QString();
    if (target >= 0) {
        m_tracks[target].lyricsPath.clear();
    }
    // 风险对策：先解除引用并落索引，再删除文件；任一步失败都回滚到删除前状态。
    if (!oldPath.isEmpty() && !saveIndex()) {
        m_tracks[target].lyricsPath = oldPath;
        showToast(QStringLiteral("删除失败：索引保存失败"));
        return;
    }
    QString error;
    if (!AppStorage::removeLyricsFromLibrary(path, &error)) {
        if (target >= 0) {
            m_tracks[target].lyricsPath = oldPath;
            saveIndex();
        }
        showToast(QStringLiteral("删除歌词失败：%1").arg(error));
        return;
    }

    refreshDetail();
    refreshLyricsStage();
    refreshLyricsMgr();
    showToast(QStringLiteral("已删除歌词，关联曲目回到无歌词状态"));
}

void MainWindow::showToast(const QString &message)
{
    m_toastText->setText(message);
    m_toastIcon->setPixmap(Icons::icon(QStringLiteral("check"), Theme::palette().accentLight.name()).pixmap(32, 32));
    m_toast->adjustSize();

    const QRect host = centralWidget()->rect();
    const QPoint target((host.width() - m_toast->width()) / 2,
                        (host.height() - m_toast->height()) / 2 + 80);
    const QPoint from(target.x(), target.y() + 20);

    m_toastTimer->stop();

    auto *slide = new QPropertyAnimation(m_toast, "pos", this);
    slide->setDuration(240);
    slide->setStartValue(from);
    slide->setEndValue(target);
    slide->start(QAbstractAnimation::DeleteWhenStopped);

    m_toastSeconds = 5;
    m_toastCountdown->setText(QStringLiteral("5s"));
    m_toastPaused = false;
    m_toast->move(from);
    m_toast->raise();
    m_toast->show();
    m_toastTimer->start();
}

QString MainWindow::formatTime(qint64 ms) const
{
    const qint64 sec = qMax<qint64>(0, ms / 1000);
    return QStringLiteral("%1:%2").arg(sec / 60, 2, 10, QLatin1Char('0')).arg(sec % 60, 2, 10, QLatin1Char('0'));
}

bool MainWindow::isAudioFile(const QString &path)
{
    static const QStringList extensions = {
        QStringLiteral("mp3"), QStringLiteral("wav"), QStringLiteral("flac"),
        QStringLiteral("ogg"), QStringLiteral("oga"), QStringLiteral("m4a"),
        QStringLiteral("aac"), QStringLiteral("wma"), QStringLiteral("ape"),
        QStringLiteral("opus"), QStringLiteral("aiff"), QStringLiteral("alac"),
        QStringLiteral("mp4"), QStringLiteral("mkv")
    };
    return extensions.contains(QFileInfo(path).suffix().toLower());
}
