#pragma once

#include <QObject>
#include <QPoint>
#include <QSize>
#include <QString>

namespace qclip {

enum class PopupMode : int {
    Cursor = 0,
    Center = 1,
    RememberLast = 2
};

class Settings : public QObject {
    Q_OBJECT
public:
    explicit Settings(QObject *parent = nullptr);

    QString hotkey() const;
    void setHotkey(const QString &hotkey);

    bool darkTheme() const;
    void setDarkTheme(bool dark);

    bool autoPaste() const;
    void setAutoPaste(bool enabled);

    int maxHistory() const;
    void setMaxHistory(int count);

    PopupMode popupMode() const;
    void setPopupMode(PopupMode mode);

    bool autostart() const;
    void setAutostart(bool enabled);

    QPoint lastWindowPos() const;
    void setLastWindowPos(const QPoint &pos);

    QSize lastWindowSize() const;
    void setLastWindowSize(const QSize &size);

    void sync();

signals:
    void changed();

private:
    QString autostartFilePath() const;

    QString m_hotkey;
    bool m_darkTheme = true;
    bool m_autoPaste = true;
    int m_maxHistory = 500;
    PopupMode m_popupMode = PopupMode::Cursor;
    QPoint m_lastPos;
    QSize m_lastSize;
};

} // namespace qclip
