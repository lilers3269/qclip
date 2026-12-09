#include "ui/main_window.h"
#include "core/clipboard_manager.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/global_hotkey.h"
#include "platform/x11_helper.h"
#include "ui/app_icon.h"
#include "ui/clip_item_delegate.h"
#include "ui/clip_list_model.h"
#include "ui/settings_dialog.h"
#include "ui/theme.h"

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCursor>
#include <QEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QScreen>
#include <QSizeGrip>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace qclip {

MainWindow::MainWindow(Database *db,
                       Settings *settings,
                       ClipboardManager *clipboard,
                       GlobalHotkey *hotkey,
                       QWidget *parent)
    : QWidget(parent)
    , m_db(db)
    , m_settings(settings)
    , m_clipboard(clipboard)
    , m_hotkey(hotkey)
{
    setWindowTitle("QClip");
    setWindowIcon(createAppIcon(64));
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setMinimumSize(320, 420);

    const QSize savedSize = m_settings->lastWindowSize();
    resize(savedSize.isValid() ? savedSize : QSize(390, 580));

    setupUi();
    setupTray();
    applyTheme();
    refreshList();

    connect(m_db, &Database::dataChanged, this, &MainWindow::refreshList);
    connect(m_settings, &Settings::changed, this, &MainWindow::onSettingsChanged);
    connect(m_hotkey, &GlobalHotkey::activated, this, &MainWindow::togglePopup);

    registerCurrentHotkey(true);
}

void MainWindow::setupUi()
{
    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    m_root = new QWidget(this);
    m_root->setObjectName("rootContainer");
    outerLayout->addWidget(m_root);

    auto *mainLayout = new QVBoxLayout(m_root);
    mainLayout->setContentsMargins(12, 10, 12, 8);
    mainLayout->setSpacing(8);

    // Header bar (draggable)
    m_headerBar = new QWidget(m_root);
    auto *headerLayout = new QHBoxLayout(m_headerBar);
    headerLayout->setContentsMargins(2, 0, 0, 0);
    headerLayout->setSpacing(6);

    auto *titleLabel = new QLabel("QClip", m_headerBar);
    titleLabel->setObjectName("titleLabel");
    headerLayout->addWidget(titleLabel);

    m_countLabel = new QLabel("0", m_headerBar);
    m_countLabel->setObjectName("countLabel");
    headerLayout->addWidget(m_countLabel);

    headerLayout->addStretch();

    m_themeBtn = new QToolButton(m_headerBar);
    m_themeBtn->setObjectName("headerBtn");
    m_themeBtn->setToolTip(QStringLiteral("切换浅色/深色主题"));
    connect(m_themeBtn, &QToolButton::clicked, this, [this]() {
        m_settings->setDarkTheme(!m_settings->darkTheme());
    });
    headerLayout->addWidget(m_themeBtn);

    m_pinWindowBtn = new QToolButton(m_headerBar);
    m_pinWindowBtn->setObjectName("headerBtn");
    m_pinWindowBtn->setText(QStringLiteral("固"));
    m_pinWindowBtn->setCheckable(true);
    m_pinWindowBtn->setToolTip(QStringLiteral("固定窗口（失去焦点不自动隐藏）"));
    connect(m_pinWindowBtn, &QToolButton::toggled, this, [this](bool checked) {
        m_keepOpen = checked;
    });
    headerLayout->addWidget(m_pinWindowBtn);

    m_settingsBtn = new QToolButton(m_headerBar);
    m_settingsBtn->setObjectName("headerBtn");
    m_settingsBtn->setText(QStringLiteral("设"));
    m_settingsBtn->setToolTip(QStringLiteral("设置"));
    connect(m_settingsBtn, &QToolButton::clicked, this, &MainWindow::openSettings);
    headerLayout->addWidget(m_settingsBtn);

    auto *closeBtn = new QToolButton(m_headerBar);
    closeBtn->setObjectName("headerBtn");
    closeBtn->setText(QStringLiteral("×"));
    closeBtn->setToolTip(QStringLiteral("隐藏窗口 (Esc)"));
    connect(closeBtn, &QToolButton::clicked, this, &QWidget::hide);
    headerLayout->addWidget(closeBtn);

    mainLayout->addWidget(m_headerBar);

    // Search input
    m_searchInput = new QLineEdit(m_root);
    m_searchInput->setObjectName("searchInput");
    m_searchInput->setClearButtonEnabled(true);
    m_searchInput->setPlaceholderText(QStringLiteral("搜索历史... (↑↓选择 · Enter粘贴 · 1-9快贴)"));
    m_searchInput->installEventFilter(this);
    connect(m_searchInput, &QLineEdit::textChanged, this, &MainWindow::refreshList);
    mainLayout->addWidget(m_searchInput);

    // Filter pills
    auto *filterRow = new QHBoxLayout();
    filterRow->setContentsMargins(0, 0, 0, 0);
    filterRow->setSpacing(6);

    m_filterGroup = new QButtonGroup(this);
    m_filterGroup->setExclusive(true);

    struct FilterDef { const char *label; FilterMode mode; };
    const FilterDef filters[] = {
        {"全部", FilterMode::All},
        {"文本", FilterMode::Text},
        {"图片", FilterMode::Image},
        {"文件", FilterMode::Files},
        {"收藏", FilterMode::Favorite}
    };

    for (const auto &f : filters) {
        auto *btn = new QPushButton(QString::fromUtf8(f.label), m_root);
        btn->setObjectName("filterPill");
        btn->setCheckable(true);
        btn->setFocusPolicy(Qt::NoFocus);
        if (f.mode == FilterMode::All) btn->setChecked(true);
        m_filterGroup->addButton(btn, static_cast<int>(f.mode));
        filterRow->addWidget(btn);
    }
    filterRow->addStretch();
    connect(m_filterGroup, SIGNAL(buttonClicked(int)), this, SLOT(onFilterChanged(int)));
    mainLayout->addLayout(filterRow);

    // Clip list
    m_model = new ClipListModel(m_db, this);
    m_delegate = new ClipItemDelegate(m_model, this);

    m_listView = new QListView(m_root);
    m_listView->setObjectName("clipList");
    m_listView->setModel(m_model);
    m_listView->setItemDelegate(m_delegate);
    m_listView->setUniformItemSizes(true);
    m_listView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_listView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_listView->setMouseTracking(true);
    m_listView->viewport()->setMouseTracking(true);
    m_listView->viewport()->installEventFilter(this);
    m_listView->installEventFilter(this);
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_listView, &QListView::customContextMenuRequested, this, &MainWindow::onShowContextMenu);
    mainLayout->addWidget(m_listView, 1);

    // Footer bar
    auto *footerRow = new QHBoxLayout();
    footerRow->setContentsMargins(2, 0, 0, 0);
    footerRow->setSpacing(6);

    m_footerHint = new QLabel(m_root);
    m_footerHint->setObjectName("footerHint");
    footerRow->addWidget(m_footerHint);
    footerRow->addStretch();

    auto *clearBtn = new QPushButton(QStringLiteral("清空历史"), m_root);
    clearBtn->setObjectName("clearBtn");
    clearBtn->setFocusPolicy(Qt::NoFocus);
    clearBtn->setToolTip(QStringLiteral("清空普通历史记录（保留置顶和收藏）"));
    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::onClearHistory);
    footerRow->addWidget(clearBtn);

    auto *grip = new QSizeGrip(m_root);
    grip->setFixedSize(12, 12);
    footerRow->addWidget(grip, 0, Qt::AlignBottom | Qt::AlignRight);

    mainLayout->addLayout(footerRow);
}

void MainWindow::setupTray()
{
    m_trayIcon = new QSystemTrayIcon(createAppIcon(64), this);
    m_trayIcon->setToolTip("QClip - 轻量级剪贴板管理器");

    m_trayMenu = new QMenu(this);
    m_showAction = m_trayMenu->addAction(QStringLiteral("显示 / 隐藏 (%1)").arg(m_settings->hotkey()));
    connect(m_showAction, &QAction::triggered, this, &MainWindow::togglePopup);

    m_pauseAction = m_trayMenu->addAction(QStringLiteral("暂停监听剪贴板"));
    m_pauseAction->setCheckable(true);
    connect(m_pauseAction, &QAction::toggled, this, [this](bool paused) {
        m_clipboard->setPaused(paused);
        m_trayIcon->setToolTip(paused
            ? QStringLiteral("QClip - 已暂停监听")
            : QStringLiteral("QClip - 轻量级剪贴板管理器"));
    });

    auto *settingsAction = m_trayMenu->addAction(QStringLiteral("设置..."));
    connect(settingsAction, &QAction::triggered, this, &MainWindow::openSettings);

    m_trayMenu->addSeparator();

    auto *clearAction = m_trayMenu->addAction(QStringLiteral("清空非收藏历史"));
    connect(clearAction, &QAction::triggered, this, &MainWindow::onClearHistory);

    auto *quitAction = m_trayMenu->addAction(QStringLiteral("退出 QClip"));
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

    m_trayIcon->setContextMenu(m_trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::onTrayActivated);
    m_trayIcon->show();
}

void MainWindow::applyTheme()
{
    const ThemePalette pal = getThemePalette(m_settings->darkTheme());
    setStyleSheet(buildWindowStyleSheet(pal));
    m_delegate->setPalette(pal);
    m_themeBtn->setText(m_settings->darkTheme() ? QStringLiteral("浅") : QStringLiteral("深"));
    if (X11Helper::isX11()) {
        m_footerHint->setText(QStringLiteral("%1 呼出 · 1-9 快贴 · 右键更多").arg(m_settings->hotkey()));
    } else {
        m_footerHint->setText(QStringLiteral("%1 呼出 · 点击复制后按 Ctrl+V 粘贴").arg(m_settings->hotkey()));
    }
    if (m_showAction) {
        m_showAction->setText(QStringLiteral("显示 / 隐藏 (%1)").arg(m_settings->hotkey()));
    }
    m_listView->viewport()->update();
}

void MainWindow::refreshList()
{
    const QList<ClipItem> items = m_db->queryClips(m_searchInput->text(), m_filterMode, 250);
    m_model->setItems(items);
    m_countLabel->setText(QString::number(items.size()));
    if (m_model->rowCount() > 0) {
        m_listView->setCurrentIndex(m_model->index(0, 0));
    }
}

void MainWindow::registerCurrentHotkey(bool showNoticeOnFail)
{
    const QString hk = m_settings->hotkey();
    if (!m_hotkey->registerHotkey(hk) && showNoticeOnFail && m_trayIcon && m_trayIcon->isVisible()) {
        const QString reason = m_hotkey->lastError().isEmpty()
            ? QStringLiteral("可能已被其他程序占用")
            : m_hotkey->lastError();
        m_trayIcon->showMessage(
            "QClip",
            QStringLiteral("全局快捷键 %1 注册失败（%2），请在设置中更换。").arg(hk, reason),
            QSystemTrayIcon::Warning,
            4000);
    }
}

void MainWindow::onSettingsChanged()
{
    applyTheme();
    if (m_hotkey->currentHotkey() != m_settings->hotkey()) {
        registerCurrentHotkey(true);
    }
}

void MainWindow::positionWindow()
{
    const QPoint cursorPos = QCursor::pos();
    QScreen *screen = QGuiApplication::screenAt(cursorPos);
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (!screen) return;

    const QRect avail = screen->availableGeometry();
    QPoint targetPos;

    switch (m_settings->popupMode()) {
    case PopupMode::Center:
        targetPos = QPoint(
            avail.left() + (avail.width() - width()) / 2,
            avail.top() + (avail.height() - height()) / 2);
        break;
    case PopupMode::RememberLast:
        targetPos = m_settings->lastWindowPos();
        if (targetPos.x() < 0 || targetPos.y() < 0) {
            targetPos = QPoint(
                avail.left() + (avail.width() - width()) / 2,
                avail.top() + (avail.height() - height()) / 2);
        }
        break;
    case PopupMode::Cursor:
    default:
        targetPos = cursorPos + QPoint(14, 14);
        break;
    }

    // Clamp strictly inside screen bounds
    const int x = qBound(avail.left() + 8, targetPos.x(), qMax(avail.left() + 8, avail.right() - width() - 8));
    const int y = qBound(avail.top() + 8, targetPos.y(), qMax(avail.top() + 8, avail.bottom() - height() - 8));
    move(x, y);
}

void MainWindow::showPopup()
{
    if (!isVisible()) {
        const quint64 active = X11Helper::activeWindowId();
        if (active != 0 && active != static_cast<quint64>(winId())) {
            m_prevWindowId = active;
            m_prevAppClass = X11Helper::windowAppClass(active);
        }
        positionWindow();
    }

    m_searchInput->blockSignals(true);
    m_searchInput->clear();
    m_searchInput->blockSignals(false);
    m_clipboard->syncCurrentClipboard();
    refreshList();

    show();
    raise();
    if (X11Helper::isX11()) {
        activateWindow();
    }
    m_searchInput->setFocus();
}

void MainWindow::togglePopup()
{
    if (isVisible() && isActiveWindow()) {
        hide();
    } else if (isVisible()) {
        hide();
    } else {
        showPopup();
    }
}

void MainWindow::pasteRow(int row, bool plainTextOnly, bool copyOnly)
{
    const ClipItem *item = m_model->itemAt(row);
    if (!item) return;

    const ClipItem itemCopy = *item;
    if (!m_clipboard->applyToClipboard(itemCopy, plainTextOnly)) {
        return;
    }

    const bool shouldAutoPaste = X11Helper::isX11() && !copyOnly && m_settings->autoPaste() && !m_keepOpen;
    if (!m_keepOpen) {
        if (X11Helper::isX11()) {
            hide();
        } else {
            // Give Wayland compositor a moment to receive wl_data_device.set_selection while focused
            QTimer::singleShot(70, this, [this]() {
                if (!m_keepOpen) {
                    hide();
                }
            });
        }
    } else {
        m_footerHint->setText(QStringLiteral("✓ 已复制到剪贴板，可按 Ctrl+V 粘贴"));
        QTimer::singleShot(1800, this, &MainWindow::applyTheme);
    }

    if (shouldAutoPaste && m_prevWindowId != 0) {
        const quint64 targetWin = m_prevWindowId;
        const bool isTerm = X11Helper::isTerminalApp(m_prevAppClass);
        X11Helper::activateWindow(targetWin);
        QTimer::singleShot(110, this, [isTerm]() {
            X11Helper::sendPasteShortcut(isTerm);
        });
    }
}

void MainWindow::moveSelection(int delta)
{
    const int count = m_model->rowCount();
    if (count <= 0) return;

    int row = m_listView->currentIndex().isValid() ? m_listView->currentIndex().row() : 0;
    row = qBound(0, row + delta, count - 1);
    const QModelIndex nextIdx = m_model->index(row, 0);
    m_listView->setCurrentIndex(nextIdx);
    m_listView->scrollTo(nextIdx, QAbstractItemView::EnsureVisible);
}

void MainWindow::onTrayActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        togglePopup();
    }
}

void MainWindow::onFilterChanged(int id)
{
    m_filterMode = static_cast<FilterMode>(id);
    refreshList();
    m_searchInput->setFocus();
}

void MainWindow::onClearHistory()
{
    m_inModalDialog = true;
    const auto ret = QMessageBox::question(
        this,
        QStringLiteral("清空历史记录"),
        QStringLiteral("确定清空所有普通剪贴板历史吗？\n（已置顶和已收藏的条目会被保留）"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    m_inModalDialog = false;

    if (ret == QMessageBox::Yes) {
        m_db->clearHistory(true);
    }
}

void MainWindow::openSettings()
{
    m_inModalDialog = true;
    SettingsDialog dlg(m_settings, this);
    dlg.exec();
    m_inModalDialog = false;
}

void MainWindow::onShowContextMenu(const QPoint &pos)
{
    const QModelIndex idx = m_listView->indexAt(pos);
    if (!idx.isValid()) return;

    const ClipItem *item = m_model->itemAt(idx.row());
    if (!item) return;

    const qint64 itemId = item->id;
    const int row = idx.row();
    const bool isPinned = item->pinned;
    const bool isFav = item->favorite;

    QMenu menu(this);
    auto *pasteAct = menu.addAction(QStringLiteral("粘贴"));
    auto *plainAct = menu.addAction(QStringLiteral("纯文本粘贴"));
    auto *copyOnlyAct = menu.addAction(QStringLiteral("仅复制到剪贴板"));
    menu.addSeparator();
    auto *pinAct = menu.addAction(isPinned ? QStringLiteral("取消置顶") : QStringLiteral("置顶条目"));
    auto *favAct = menu.addAction(isFav ? QStringLiteral("取消收藏") : QStringLiteral("加入收藏"));
    menu.addSeparator();
    auto *delAct = menu.addAction(QStringLiteral("删除此条"));

    m_inModalDialog = true;
    QAction *chosen = menu.exec(m_listView->viewport()->mapToGlobal(pos));
    m_inModalDialog = false;

    if (!chosen) return;
    if (chosen == pasteAct) {
        pasteRow(row, false, false);
    } else if (chosen == plainAct) {
        pasteRow(row, true, false);
    } else if (chosen == copyOnlyAct) {
        pasteRow(row, false, true);
    } else if (chosen == pinAct) {
        m_db->togglePin(itemId);
    } else if (chosen == favAct) {
        m_db->toggleFavorite(itemId);
    } else if (chosen == delAct) {
        m_db->deleteClip(itemId);
    }
}

bool MainWindow::event(QEvent *e)
{
    if (e->type() == QEvent::WindowDeactivate) {
        if (!m_keepOpen && !m_inModalDialog && isVisible()) {
            hide();
        }
    }
    return QWidget::event(e);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *e)
{
    if (watched == m_listView->viewport()) {
        if (e->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent *>(e);
            const QModelIndex idx = m_listView->indexAt(me->pos());
            m_delegate->setHoveredRow(idx.isValid() ? idx.row() : -1);
            m_listView->viewport()->update();
        } else if (e->type() == QEvent::Leave) {
            m_delegate->setHoveredRow(-1);
            m_listView->viewport()->update();
        } else if (e->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(e);
            if (me->button() == Qt::LeftButton) {
                const QModelIndex idx = m_listView->indexAt(me->pos());
                if (idx.isValid()) {
                    const ClipItem *item = m_model->itemAt(idx.row());
                    if (item) {
                        const CardAction act = m_delegate->hitTestAction(m_listView->visualRect(idx), me->pos());
                        if (act == CardAction::Pin) {
                            m_db->togglePin(item->id);
                            return true;
                        }
                        if (act == CardAction::Favorite) {
                            m_db->toggleFavorite(item->id);
                            return true;
                        }
                        if (act == CardAction::Delete) {
                            m_db->deleteClip(item->id);
                            return true;
                        }
                        const bool plainOnly = (me->modifiers() & Qt::ShiftModifier) != 0;
                        pasteRow(idx.row(), plainOnly, false);
                        return true;
                    }
                }
            }
        }
        return false;
    }

    if ((watched == m_searchInput || watched == m_listView) && e->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(e);
        const int key = ke->key();
        const Qt::KeyboardModifiers mods = ke->modifiers();

        if (key == Qt::Key_Escape) {
            hide();
            return true;
        }
        if (key == Qt::Key_Down) {
            moveSelection(1);
            return true;
        }
        if (key == Qt::Key_Up) {
            moveSelection(-1);
            return true;
        }
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            const QModelIndex idx = m_listView->currentIndex();
            if (idx.isValid()) {
                const bool plainOnly = (mods & (Qt::ShiftModifier | Qt::ControlModifier)) != 0;
                pasteRow(idx.row(), plainOnly, false);
            }
            return true;
        }
        // Quick paste 1..9: Alt+1..9 always works; bare 1..9 works when search box is empty
        if (key >= Qt::Key_1 && key <= Qt::Key_9) {
            const bool altQuick = (mods == Qt::AltModifier);
            const bool bareQuick = (mods == Qt::NoModifier && m_searchInput->text().isEmpty());
            if (altQuick || bareQuick) {
                const int targetRow = key - Qt::Key_1;
                if (targetRow < m_model->rowCount()) {
                    pasteRow(targetRow, false, false);
                    return true;
                }
            }
        }
        if (key == Qt::Key_Delete && m_searchInput->text().isEmpty()) {
            const QModelIndex idx = m_listView->currentIndex();
            if (idx.isValid()) {
                if (const ClipItem *item = m_model->itemAt(idx.row())) {
                    m_db->deleteClip(item->id);
                    return true;
                }
            }
        }
    }

    return QWidget::eventFilter(watched, e);
}

void MainWindow::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton && m_headerBar->geometry().contains(e->pos())) {
        m_dragging = true;
        m_dragOffset = e->globalPos() - frameGeometry().topLeft();
        e->accept();
        return;
    }
    QWidget::mousePressEvent(e);
}

void MainWindow::mouseMoveEvent(QMouseEvent *e)
{
    if (m_dragging && (e->buttons() & Qt::LeftButton)) {
        move(e->globalPos() - m_dragOffset);
        e->accept();
        return;
    }
    QWidget::mouseMoveEvent(e);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *e)
{
    if (m_dragging && e->button() == Qt::LeftButton) {
        m_dragging = false;
        m_settings->setLastWindowPos(pos());
        e->accept();
        return;
    }
    QWidget::mouseReleaseEvent(e);
}

void MainWindow::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    if (isVisible()) {
        m_settings->setLastWindowSize(size());
    }
}

} // namespace qclip
