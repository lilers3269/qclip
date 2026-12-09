#pragma once

#include "core/clip_item.h"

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
    ~MainWindow() override = default;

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

private:
    void setupUi();
    void setupTray();
    void positionWindow();
    void pasteRow(int row, bool plainTextOnly, bool copyOnly);
    void openDetailForRow(int row);
    void togglePreviewForRow(int row);
    void moveSelection(int delta);
    void refreshTagCombo();
    void updateEmptyState();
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
    QPropertyAnimation *m_windowFadeAnim = nullptr;
    QTimer m_hoverTimer;

    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_trayMenu = nullptr;
    QAction *m_pauseAction = nullptr;
    QAction *m_showAction = nullptr;

    FilterMode m_filterMode = FilterMode::All;
    QString m_tagFilter;
    int m_hoverRow = -1;
    QPoint m_hoverGlobalPos;
    bool m_keepOpen = false;
    bool m_inModalDialog = false;
    bool m_hidingAnimated = false;
    bool m_dragging = false;
    QPoint m_dragOffset;

    quint64 m_prevWindowId = 0;
    QString m_prevAppClass;
};

} // namespace qclip
