#pragma once

#include "core/clip_item.h"
#include "platform/wayland_clipboard.h"

#include <QObject>
#include <QString>
#include <QTimer>

namespace qclip {

class Database;
class Settings;
class X11ClipboardWatcher;

class ClipboardManager : public QObject {
    Q_OBJECT
public:
    ClipboardManager(Database *db, Settings *settings, QObject *parent = nullptr);
    ~ClipboardManager() override;

    void start();
    void syncCurrentClipboard();
    void setPaused(bool paused);
    bool isPaused() const;

    bool applyToClipboard(const ClipItem &item, bool plainTextOnly = false);

signals:
    void itemCaptured(const ClipItem &item);

private slots:
    void onClipboardDataChanged();
    void processClipboard();
    void onBackgroundCaptured(const qclip::CapturedClipboardData &data);
    void onWaylandWatcherReady(bool supported);

private:
    static QString sha256Hex(const QByteArray &data);
    static ClipType detectTextType(const QString &text);
    void saveCapturedItem(ClipItem &item);

    Database *m_db;
    Settings *m_settings;
    WaylandClipboardWatcher *m_waylandWatcher = nullptr;
    X11ClipboardWatcher *m_x11Watcher = nullptr;
    QTimer m_debounceTimer;
    bool m_paused = false;
    QString m_ignoreHash;
    qint64 m_ignoreUntilMs = 0;
};

} // namespace qclip
