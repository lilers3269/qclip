#pragma once

#include <QObject>
#include <QPoint>
#include <QSize>
#include <QString>
#include <QStringList>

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

enum class EdgeDockSide : int {
    Right = 0,
    Left = 1,
    Top = 2
};

enum class MouseAction : int {
    Copy = 0,
    CopyPlainText = 1,
    OpenDetail = 2,
    TogglePin = 3,
    ToggleFavorite = 4,
    Delete = 5,
    SelectOnly = 6,
    None = 7
};

class Settings : public QObject {
    Q_OBJECT
public:
    explicit Settings(QObject *parent = nullptr);

    // General & Hotkey
    QString hotkey() const;
    void setHotkey(const QString &hotkey);
    PopupMode popupMode() const;
    void setPopupMode(PopupMode mode);
    bool autostart() const;
    void setAutostart(bool enabled);

    // Edge Auto-Hide Dock
    bool edgeDockEnabled() const;
    void setEdgeDockEnabled(bool enabled);
    EdgeDockSide edgeDockSide() const;
    void setEdgeDockSide(EdgeDockSide side);
    int edgeHideDelayMs() const;
    void setEdgeHideDelayMs(int ms);

    // Appearance & Background
    QString themePreset() const;
    void setThemePreset(const QString &preset);
    bool darkTheme() const;
    void setDarkTheme(bool dark);
    int windowOpacity() const; // 65..100
    void setWindowOpacity(int percent);
    QString backgroundImagePath() const;
    void setBackgroundImagePath(const QString &path);
    int backgroundImageOpacity() const; // 10..90
    void setBackgroundImageOpacity(int percent);
    int windowRadius() const; // 0..20
    void setWindowRadius(int px);
    int fontSize() const; // 11..16
    void setFontSize(int px);
    RowDensity rowDensity() const;
    void setRowDensity(RowDensity density);
    bool animationsEnabled() const;
    void setAnimationsEnabled(bool enabled);
    bool hoverPreviewEnabled() const;
    void setHoverPreviewEnabled(bool enabled);

    // Interaction & Sound
    MouseAction leftClickAction() const;
    void setLeftClickAction(MouseAction act);
    MouseAction doubleClickAction() const;
    void setDoubleClickAction(MouseAction act);
    MouseAction middleClickAction() const;
    void setMiddleClickAction(MouseAction act);
    bool autoPaste() const;
    void setAutoPaste(bool enabled);
    bool hideAfterCopy() const;
    void setHideAfterCopy(bool enabled);
    bool moveToTopOnCopy() const;
    void setMoveToTopOnCopy(bool enabled);
    bool clearSearchOnShow() const;
    void setClearSearchOnShow(bool enabled);
    bool soundEnabled() const;
    void setSoundEnabled(bool enabled);
    bool toastEnabled() const;
    void setToastEnabled(bool enabled);

    // Clipboard & Privacy
    int maxHistory() const;
    void setMaxHistory(int count);
    bool captureText() const;
    void setCaptureText(bool enabled);
    bool captureHtml() const;
    void setCaptureHtml(bool enabled);
    bool captureImages() const;
    void setCaptureImages(bool enabled);
    bool captureFiles() const;
    void setCaptureFiles(bool enabled);
    int maxImageSizeMB() const;
    void setMaxImageSizeMB(int mb);
    QString appBlacklist() const;
    void setAppBlacklist(const QString &csv);
    QStringList appBlacklistList() const;
    QString keywordBlacklist() const;
    void setKeywordBlacklist(const QString &csv);
    QStringList keywordBlacklistList() const;

    // Geometry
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
    PopupMode m_popupMode = PopupMode::Cursor;

    bool m_edgeDockEnabled = false;
    EdgeDockSide m_edgeDockSide = EdgeDockSide::Right;
    int m_edgeHideDelayMs = 350;

    QString m_themePreset;
    int m_windowOpacity = 96;
    QString m_bgImagePath;
    int m_bgImageOpacity = 30;
    int m_windowRadius = 14;
    int m_fontSize = 13;
    RowDensity m_rowDensity = RowDensity::Comfortable;
    bool m_animationsEnabled = true;
    bool m_hoverPreviewEnabled = true;

    MouseAction m_leftClickAction = MouseAction::Copy;
    MouseAction m_doubleClickAction = MouseAction::OpenDetail;
    MouseAction m_middleClickAction = MouseAction::OpenDetail;
    bool m_autoPaste = true;
    bool m_hideAfterCopy = true;
    bool m_moveToTopOnCopy = true;
    bool m_clearSearchOnShow = true;
    bool m_soundEnabled = false;
    bool m_toastEnabled = true;

    int m_maxHistory = 500;
    bool m_captureText = true;
    bool m_captureHtml = true;
    bool m_captureImages = true;
    bool m_captureFiles = true;
    int m_maxImageSizeMB = 20;
    QString m_appBlacklist;
    QString m_keywordBlacklist;

    QPoint m_lastPos;
    QSize m_lastSize;
};

} // namespace qclip
