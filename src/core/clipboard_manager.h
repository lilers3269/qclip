#pragma once

#include "core/clip_item.h"

#include <QObject>
#include <QString>
#include <QTimer>

namespace qclip {

class Database;
class Settings;

class ClipboardManager : public QObject {
    Q_OBJECT
public:
    ClipboardManager(Database *db, Settings *settings, QObject *parent = nullptr);

    void start();
    void setPaused(bool paused);
    bool isPaused() const;

    bool applyToClipboard(const ClipItem &item, bool plainTextOnly = false);

signals:
    void itemCaptured(const ClipItem &item);

private slots:
    void onClipboardDataChanged();
    void processClipboard();

private:
    static QString sha256Hex(const QByteArray &data);
    static ClipType detectTextType(const QString &text);

    Database *m_db;
    Settings *m_settings;
    QTimer m_debounceTimer;
    bool m_paused = false;
    QString m_ignoreHash;
    qint64 m_ignoreUntilMs = 0;
};

} // namespace qclip
