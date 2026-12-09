#pragma once

#include "core/clip_item.h"
#include "core/settings.h"

#include <QPixmap>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QWidget>

class QAction;
class QButtonGroup;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListView;
class QMenu;
class QPropertyAnimation;
class QPushButton;
class QToolButton;

namespace qclip {

class ClipboardManager;
class ClipItemDelegate;
class ClipListModel;
class Database;
class EdgeDockHandle;
class GlobalHotkey;
class PreviewPopup;
class Settings;
class ToastOverlay;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    MainWindow(Database *db,
               Settings *settings,
               ClipboardManager *clipboard,
               GlobalHotkey *hotkey,
               QWidget *parent = nullptr);
    ~MainWindow() override;

public slots:
    void showPopup();
    void hidePopup();
    void togglePopup();
    void refreshList();
    void applyTheme();
    void openSettings();

protected:
    bool event(QEvent *e) override;
    bool eventFilter(QObject *watched, QEvent *e) override;
    void paintEvent(QPaintEvent *e) override;
    void enterEvent(QEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;

private slots:
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);
    void onFilterChanged(int id);
    void onTagFilterChanged(int index);
    void onClearHistory();
    void onShowContextMenu(const QPoint &pos);
    void onSettingsChanged();
    void onHoverPreviewTimeout();
    void onCycleTheme();
    void onEdgeTriggered();
    void onEdgeHideTimeout();

private:
    void setupUi();
    void setupTray();
    QPoint computeTargetPos(bool forEdgeDock) const;
    void applyWindowPosition(bool forEdgeDock);
    void syncEdgeDockHandle();
    void executeMouseAction(MouseAction action, int row);
    void pasteRow(int row, bool plainTextOnly, bool copyOnly);
    void openDetailForRow(int row);
    void togglePreviewForRow(int row);
    void moveSelection(int delta);
    void refreshTagCombo();
    void updateEmptyState();
    void showToast(const QString &msg, int durationMs = 1200);
    void registerCurrentHotkey(bool showNoticeOnFail);

    Database *m_db;
    Settings *m_settings;
    ClipboardManager *m_clipboard;
    GlobalHotkey *m_hotkey;

    QWidget *m_root = nullptr;
    QWidget *m_headerBar = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_footerHint = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QToolButton *m_themeBtn = nullptr;
    QToolButton *m_pinWindowBtn = nullptr;
    QToolButton *m_settingsBtn = nullptr;
    QToolButton *m_closeBtn = nullptr;
    QFrame *m_searchBox = nullptr;
    QLabel *m_searchIconLbl = nullptr;
    QLineEdit *m_searchInput = nullptr;
    QPushButton *m_clearBtn = nullptr;
    QButtonGroup *m_filterGroup = nullptr;
    QComboBox *m_tagFilterCombo = nullptr;
    QListView *m_listView = nullptr;
    ClipListModel *m_model = nullptr;
    ClipItemDelegate *m_delegate = nullptr;
    ToastOverlay *m_toast = nullptr;
    PreviewPopup *m_previewPopup = nullptr;
    EdgeDockHandle *m_edgeHandle = nullptr;
    QPropertyAnimation *m_windowFadeAnim = nullptr;
    QTimer m_hoverTimer;
    QTimer m_edgeHideTimer;

    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_trayMenu = nullptr;
    QAction *m_pauseAction = nullptr;
    QAction *m_showAction = nullptr;

    QString m_loadedBgPath;
    QPixmap m_bgPixmap;

    FilterMode m_filterMode = FilterMode::All;
    QString m_tagFilter;
    int m_hoverRow = -1;
    QPoint m_hoverGlobalPos;
    bool m_keepOpen = false;
    bool m_inModalDialog = false;
    bool m_hidingAnimated = false;
    bool m_openedFromEdge = false;
    bool m_dragging = false;
    QPoint m_dragOffset;

    quint64 m_prevWindowId = 0;
    QString m_prevAppClass;
};

} // namespace qclip
