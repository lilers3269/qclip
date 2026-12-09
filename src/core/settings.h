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

enum class RowDensity : int {
    Compact = 0,
    Comfortable = 1,
    Spacious = 2
};

class Settings : public QObject {
    Q_OBJECT
public:
    explicit Settings(QObject *parent = nullptr);

    QString hotkey() const;
    void setHotkey(const QString &hotkey);

    QString themePreset() const;
    void setThemePreset(const QString &preset);

    bool darkTheme() const;
    void setDarkTheme(bool dark);

    int windowOpacity() const; // 65..100
    void setWindowOpacity(int percent);

    RowDensity rowDensity() const;
    void setRowDensity(RowDensity density);

    bool animationsEnabled() const;
    void setAnimationsEnabled(bool enabled);

    bool hoverPreviewEnabled() const;
    void setHoverPreviewEnabled(bool enabled);

    bool autoPaste() const;
    void setAutoPaste(bool enabled);

    bool hideAfterCopy() const;
    void setHideAfterCopy(bool enabled);

    int maxHistory() const;
    void setMaxHistory(int count);

    bool captureImages() const;
    void setCaptureImages(bool enabled);

    int maxImageSizeMB() const;
    void setMaxImageSizeMB(int mb);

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
    QString m_themePreset;
    int m_windowOpacity = 96;
    RowDensity m_rowDensity = RowDensity::Comfortable;
    bool m_animationsEnabled = true;
    bool m_hoverPreviewEnabled = true;
    bool m_autoPaste = true;
    bool m_hideAfterCopy = true;
    int m_maxHistory = 500;
    bool m_captureImages = true;
    int m_maxImageSizeMB = 20;
    PopupMode m_popupMode = PopupMode::Cursor;
    QPoint m_lastPos;
    QSize m_lastSize;
};

} // namespace qclip
