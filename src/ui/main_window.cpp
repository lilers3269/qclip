#include "ui/main_window.h"
#include "core/clipboard_manager.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/global_hotkey.h"
#include "platform/sound_player.h"
#include "platform/wayland_window_helper.h"
#include "platform/x11_helper.h"
#include "ui/app_icon.h"
#include "ui/clip_detail_dialog.h"
#include "ui/clip_item_delegate.h"
#include "ui/clip_list_model.h"
#include "ui/edge_dock_handle.h"
#include "ui/icons.h"
#include "ui/preview_popup.h"
#include "ui/settings_dialog.h"
#include "ui/theme.h"
#include "ui/toast_overlay.h"

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QCursor>
#include <QEasingCurve>
#include <QEvent>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScreen>
#include <QSizeGrip>
#include <QStyle>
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
    setMinimumSize(340, 440);

    const QSize savedSize = m_settings->lastWindowSize();
    resize(savedSize.isValid() ? savedSize : QSize(410, 610));

    setupUi();
    setupTray();

    m_edgeHandle = new EdgeDockHandle(nullptr);
    connect(m_edgeHandle, &EdgeDockHandle::triggered, this, &MainWindow::onEdgeTriggered);

    m_windowFadeAnim = new QPropertyAnimation(this, "windowOpacity", this);
    m_windowFadeAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_windowFadeAnim, &QPropertyAnimation::finished, this, [this]() {
        if (m_hidingAnimated) {
            m_hidingAnimated = false;
            QWidget::hide();
            syncEdgeDockHandle();
        }
    });

    m_hoverTimer.setSingleShot(true);
    m_hoverTimer.setInterval(420);
    connect(&m_hoverTimer, &QTimer::timeout, this, &MainWindow::onHoverPreviewTimeout);

    m_edgeHideTimer.setSingleShot(true);
    connect(&m_edgeHideTimer, &QTimer::timeout, this, &MainWindow::onEdgeHideTimeout);

    applyTheme();
    refreshList();
    syncEdgeDockHandle();

    connect(m_db, &Database::dataChanged, this, &MainWindow::refreshList);
    connect(m_settings, &Settings::changed, this, &MainWindow::onSettingsChanged);
    connect(m_hotkey, &GlobalHotkey::activated, this, &MainWindow::togglePopup);
    connect(m_clipboard, &ClipboardManager::itemCaptured, this, [this](const ClipItem &) {
        if (m_settings->soundEnabled()) {
            SoundPlayer::play(SoundPlayer::Tone::Capture);
        }
    });

    registerCurrentHotkey(true);
}

MainWindow::~MainWindow()
{
    WaylandWindowHelper::releaseWidget(this);
    if (m_edgeHandle) {
        WaylandWindowHelper::releaseWidget(m_edgeHandle);
        delete m_edgeHandle;
        m_edgeHandle = nullptr;
    }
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
    m_headerBar->setFixedHeight(32);
    auto *headerLayout = new QHBoxLayout(m_headerBar);
    headerLayout->setContentsMargins(2, 0, 0, 0);
    headerLayout->setSpacing(6);

    auto *iconLbl = new QLabel(m_headerBar);
    iconLbl->setPixmap(createAppPixmap(22, 2.0));
    iconLbl->setFixedSize(22, 22);
    headerLayout->addWidget(iconLbl);

    auto *titleLabel = new QLabel("QClip", m_headerBar);
    titleLabel->setObjectName("titleLabel");
    headerLayout->addWidget(titleLabel);

    m_countLabel = new QLabel("0", m_headerBar);
    m_countLabel->setObjectName("countLabel");
    headerLayout->addWidget(m_countLabel);

    headerLayout->addStretch();

    m_themeBtn = new QToolButton(m_headerBar);
    m_themeBtn->setObjectName("headerBtn");
    m_themeBtn->setFocusPolicy(Qt::NoFocus);
    m_themeBtn->setFixedSize(30, 30);
    m_themeBtn->setIconSize(QSize(16, 16));
    m_themeBtn->setCursor(Qt::PointingHandCursor);
    m_themeBtn->setToolTip(QStringLiteral("切换主题配色（5 套内置主题）"));
    connect(m_themeBtn, &QToolButton::clicked, this, &MainWindow::onCycleTheme);
    headerLayout->addWidget(m_themeBtn);

    m_pinWindowBtn = new QToolButton(m_headerBar);
    m_pinWindowBtn->setObjectName("headerBtn");
    m_pinWindowBtn->setFocusPolicy(Qt::NoFocus);
    m_pinWindowBtn->setFixedSize(30, 30);
    m_pinWindowBtn->setIconSize(QSize(16, 16));
    m_pinWindowBtn->setCheckable(true);
    m_pinWindowBtn->setCursor(Qt::PointingHandCursor);
    m_pinWindowBtn->setToolTip(QStringLiteral("固定窗口（失去焦点/移出边缘不自动隐藏）"));
    connect(m_pinWindowBtn, &QToolButton::toggled, this, [this](bool checked) {
        m_keepOpen = checked;
        applyTheme();
        showToast(checked ? QStringLiteral("窗口已固定") : QStringLiteral("已取消固定窗口"), 1100);
    });
    headerLayout->addWidget(m_pinWindowBtn);

    m_settingsBtn = new QToolButton(m_headerBar);
    m_settingsBtn->setObjectName("headerBtn");
    m_settingsBtn->setFocusPolicy(Qt::NoFocus);
    m_settingsBtn->setFixedSize(30, 30);
    m_settingsBtn->setIconSize(QSize(16, 16));
    m_settingsBtn->setCursor(Qt::PointingHandCursor);
    m_settingsBtn->setToolTip(QStringLiteral("打开设置中心"));
    connect(m_settingsBtn, &QToolButton::clicked, this, &MainWindow::openSettings);
    headerLayout->addWidget(m_settingsBtn);

    m_closeBtn = new QToolButton(m_headerBar);
    m_closeBtn->setObjectName("headerCloseBtn");
    m_closeBtn->setFocusPolicy(Qt::NoFocus);
    m_closeBtn->setFixedSize(30, 30);
    m_closeBtn->setIconSize(QSize(15, 15));
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    m_closeBtn->setToolTip(QStringLiteral("隐藏窗口 (Esc)"));
    connect(m_closeBtn, &QToolButton::clicked, this, &MainWindow::hidePopup);
    headerLayout->addWidget(m_closeBtn);

    mainLayout->addWidget(m_headerBar);

    // Non-clipping Spotlight search box
    m_searchBox = new QFrame(m_root);
    m_searchBox->setObjectName("searchBox");
    m_searchBox->setFixedHeight(38);
    m_searchBox->setProperty("focused", false);
    auto *searchLay = new QHBoxLayout(m_searchBox);
    searchLay->setContentsMargins(11, 0, 8, 0);
    searchLay->setSpacing(8);

    m_searchIconLbl = new QLabel(m_searchBox);
    m_searchIconLbl->setFixedSize(16, 16);
    searchLay->addWidget(m_searchIconLbl);

    m_searchInput = new QLineEdit(m_searchBox);
    m_searchInput->setObjectName("searchInput");
    m_searchInput->setClearButtonEnabled(true);
    m_searchInput->setPlaceholderText(QStringLiteral("搜索正文、备注或标签... (Space预览 · Ctrl+I详情)"));
    m_searchInput->installEventFilter(this);
    connect(m_searchInput, &QLineEdit::textChanged, this, &MainWindow::refreshList);
    searchLay->addWidget(m_searchInput, 1);

    mainLayout->addWidget(m_searchBox);

    // Filter pills + Tag filter dropdown
    auto *filterRow = new QHBoxLayout();
    filterRow->setContentsMargins(0, 0, 0, 0);
    filterRow->setSpacing(5);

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
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::NoFocus);
        if (f.mode == FilterMode::All) btn->setChecked(true);
        m_filterGroup->addButton(btn, static_cast<int>(f.mode));
        filterRow->addWidget(btn);
    }

    filterRow->addStretch();

    m_tagFilterCombo = new QComboBox(m_root);
    m_tagFilterCombo->setObjectName("tagFilterCombo");
    m_tagFilterCombo->setFocusPolicy(Qt::NoFocus);
    m_tagFilterCombo->hide();
    connect(m_tagFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onTagFilterChanged);
    filterRow->addWidget(m_tagFilterCombo);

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

    // Empty state overlay label
    m_emptyLabel = new QLabel(m_listView);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_emptyLabel->hide();

    // Footer bar
    auto *footerRow = new QHBoxLayout();
    footerRow->setContentsMargins(2, 0, 0, 0);
    footerRow->setSpacing(6);

    m_footerHint = new QLabel(m_root);
    m_footerHint->setObjectName("footerHint");
    footerRow->addWidget(m_footerHint);
    footerRow->addStretch();

    m_clearBtn = new QPushButton(QStringLiteral(" 清空"), m_root);
    m_clearBtn->setObjectName("clearBtn");
    m_clearBtn->setIconSize(QSize(13, 13));
    m_clearBtn->setCursor(Qt::PointingHandCursor);
    m_clearBtn->setFocusPolicy(Qt::NoFocus);
    m_clearBtn->setToolTip(QStringLiteral("清空普通历史记录（保留置顶和收藏）"));
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::onClearHistory);
    footerRow->addWidget(m_clearBtn);

    auto *grip = new QSizeGrip(m_root);
    grip->setFixedSize(12, 12);
    footerRow->addWidget(grip, 0, Qt::AlignBottom | Qt::AlignRight);

    mainLayout->addLayout(footerRow);

    m_toast = new ToastOverlay(m_root);
    m_previewPopup = new PreviewPopup(m_db, this);
}

void MainWindow::setupTray()
{
    m_trayIcon = new QSystemTrayIcon(createAppIcon(64), this);
    m_trayIcon->setToolTip(QStringLiteral("QClip - 轻量级剪贴板管理器"));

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

    auto *settingsAction = m_trayMenu->addAction(QStringLiteral("设置中心..."));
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

void MainWindow::showToast(const QString &msg, int durationMs)
{
    if (m_toast && m_settings->toastEnabled()) {
        m_toast->showMessage(msg, m_settings->animationsEnabled(), durationMs);
    }
}

void MainWindow::applyTheme()
{
    const ThemePalette pal = getThemePalette(m_settings->themePreset());

    // Reload custom background image if path changed
    const QString bgPath = m_settings->backgroundImagePath();
    if (bgPath != m_loadedBgPath) {
        m_loadedBgPath = bgPath;
        m_bgPixmap = bgPath.isEmpty() ? QPixmap() : QPixmap(bgPath);
    }
    const bool hasBg = !m_bgPixmap.isNull();

    setStyleSheet(buildWindowStyleSheet(pal, m_settings->windowRadius(), hasBg));
    m_delegate->setPalette(pal);
    m_delegate->setRowDensity(m_settings->rowDensity());
    m_delegate->setFontSize(m_settings->fontSize());
    m_delegate->setHasBackgroundImage(hasBg);
    if (m_toast) m_toast->setPalette(pal);
    if (m_previewPopup) m_previewPopup->setPalette(pal);
    if (m_edgeHandle) m_edgeHandle->setPalette(pal);

    const QColor iconColor = pal.textSecondary;
    const QColor activeOnAccent = (pal.dark && pal.accent.lightness() > 165) ? QColor("#0B1220") : QColor("#FFFFFF");
    if (m_themeBtn) m_themeBtn->setIcon(makeVectorIcon(VectorIcon::Palette, 16, iconColor));
    if (m_pinWindowBtn) {
        m_pinWindowBtn->setIcon(makeVectorIcon(
            m_keepOpen ? VectorIcon::PinFilled : VectorIcon::Pin,
            16, m_keepOpen ? activeOnAccent : iconColor));
    }
    if (m_settingsBtn) m_settingsBtn->setIcon(makeVectorIcon(VectorIcon::Settings, 16, iconColor));
    if (m_closeBtn) m_closeBtn->setIcon(makeVectorIcon(VectorIcon::Close, 15, iconColor));
    if (m_searchIconLbl) m_searchIconLbl->setPixmap(renderVectorPixmap(VectorIcon::Search, 15, pal.textMuted));
    if (m_clearBtn) m_clearBtn->setIcon(makeVectorIcon(VectorIcon::Trash, 13, pal.textMuted));

    if (!m_hidingAnimated) {
        setWindowOpacity(m_settings->windowOpacity() / 100.0);
    }

    if (m_emptyLabel) {
        m_emptyLabel->setStyleSheet(QString("color: %1; font-size: 13px;").arg(pal.textMuted.name()));
    }

    if (X11Helper::isX11()) {
        m_footerHint->setText(QStringLiteral("%1 呼出 · 1-9 快贴 · Space 预览 · Ctrl+I 详情").arg(m_settings->hotkey()));
    } else {
        m_footerHint->setText(QStringLiteral("%1 呼出 · 点击复制 · Space 预览 · Ctrl+I 详情").arg(m_settings->hotkey()));
    }
    if (m_showAction) {
        m_showAction->setText(QStringLiteral("显示 / 隐藏 (%1)").arg(m_settings->hotkey()));
    }

    m_listView->doItemsLayout();
    m_listView->viewport()->update();
    update();
}

void MainWindow::paintEvent(QPaintEvent *e)
{
    if (!m_bgPixmap.isNull()) {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const qreal r = static_cast<qreal>(m_settings->windowRadius());
        const QRectF bounds(rect().adjusted(0, 0, 0, 0));
        QPainterPath clip;
        clip.addRoundedRect(bounds, r, r);
        p.setClipPath(clip);

        const ThemePalette pal = getThemePalette(m_settings->themePreset());
        p.fillRect(bounds, pal.windowBg);

        // Draw aspect-fill scaled wallpaper
        const QPixmap scaled = m_bgPixmap.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        const int sx = (scaled.width() - width()) / 2;
        const int sy = (scaled.height() - height()) / 2;
        p.setOpacity(m_settings->backgroundImageOpacity() / 100.0);
        p.drawPixmap(0, 0, scaled, sx, sy, width(), height());

        // Subtle readability veil
        p.setOpacity(1.0);
        QColor veil = pal.windowBg;
        veil.setAlpha(pal.dark ? 95 : 85);
        p.fillRect(bounds, veil);
    }
    QWidget::paintEvent(e);
}

void MainWindow::syncEdgeDockHandle()
{
    if (!m_edgeHandle) return;
    if (m_settings->edgeDockEnabled() && (!isVisible() || m_hidingAnimated)) {
        m_edgeHandle->setPalette(getThemePalette(m_settings->themePreset()));
        m_edgeHandle->show();
        m_edgeHandle->updateGeometryForSide(m_settings->edgeDockSide());
    } else {
        m_edgeHandle->hide();
    }
}

void MainWindow::onEdgeTriggered()
{
    m_openedFromEdge = true;
    showPopup();
}

void MainWindow::onEdgeHideTimeout()
{
    if (!isVisible() || m_keepOpen || m_inModalDialog) return;
    if (m_settings->edgeDockEnabled()) {
        if (!frameGeometry().contains(QCursor::pos())) {
            hidePopup();
        }
    }
}

void MainWindow::enterEvent(QEvent *e)
{
    m_edgeHideTimer.stop();
    QWidget::enterEvent(e);
}

void MainWindow::leaveEvent(QEvent *e)
{
    if (m_settings->edgeDockEnabled() && !m_keepOpen && !m_inModalDialog && isVisible()) {
        m_edgeHideTimer.start(m_settings->edgeHideDelayMs());
    }
    QWidget::leaveEvent(e);
}

void MainWindow::refreshTagCombo()
{
    const QStringList tags = m_db->allTags();
    m_tagFilterCombo->blockSignals(true);
    m_tagFilterCombo->clear();
    if (tags.isEmpty()) {
        m_tagFilter.clear();
        m_tagFilterCombo->hide();
    } else {
        m_tagFilterCombo->addItem(QStringLiteral("全部标签"), QString());
        for (const QString &t : tags) {
            m_tagFilterCombo->addItem("#" + t, t);
        }
        const int idx = m_tagFilterCombo->findData(m_tagFilter);
        if (idx >= 0) {
            m_tagFilterCombo->setCurrentIndex(idx);
        } else {
            m_tagFilter.clear();
            m_tagFilterCombo->setCurrentIndex(0);
        }
        m_tagFilterCombo->show();
    }
    m_tagFilterCombo->blockSignals(false);
}

void MainWindow::updateEmptyState()
{
    if (!m_emptyLabel) return;
    if (m_model->rowCount() == 0) {
        if (!m_searchInput->text().trimmed().isEmpty() || !m_tagFilter.isEmpty()) {
            m_emptyLabel->setText(QStringLiteral("没有找到匹配的剪贴板记录\n试试更换关键词或清除筛选条件"));
        } else if (m_filterMode == FilterMode::Favorite) {
            m_emptyLabel->setText(QStringLiteral("暂无收藏内容\n点击卡片右上角星标即可收藏常用片段"));
        } else {
            m_emptyLabel->setText(QStringLiteral("剪贴板历史为空\n复制任意文本、图片或文件后将自动出现在这里"));
        }
        m_emptyLabel->setGeometry(16, 40, qMax(100, m_listView->width() - 32), qMax(80, m_listView->height() - 80));
        m_emptyLabel->show();
    } else {
        m_emptyLabel->hide();
    }
}

void MainWindow::refreshList()
{
    refreshTagCombo();
    const QList<ClipItem> items = m_db->queryClips(m_searchInput->text(), m_filterMode, m_tagFilter, 300);
    m_model->setItems(items);
    m_countLabel->setText(QString::number(items.size()));
    if (m_model->rowCount() > 0) {
        m_listView->setCurrentIndex(m_model->index(0, 0));
    }
    updateEmptyState();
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
    syncEdgeDockHandle();
    if (m_hotkey->currentHotkey() != m_settings->hotkey()) {
        registerCurrentHotkey(true);
    }
}

void MainWindow::onCycleTheme()
{
    const QList<ThemeInfo> themes = availableThemes();
    int curIdx = 0;
    for (int i = 0; i < themes.size(); ++i) {
        if (themes.at(i).id == m_settings->themePreset()) {
            curIdx = i;
            break;
        }
    }
    const ThemeInfo &next = themes.at((curIdx + 1) % themes.size());
    m_settings->setThemePreset(next.id);
    showToast(QStringLiteral("主题已切换：%1").arg(next.name), 1200);
}

QPoint MainWindow::computeTargetPos(bool forEdgeDock) const
{
    const QPoint cursorPos = QCursor::pos();
    QScreen *screen = QGuiApplication::screenAt(cursorPos);
    if (!screen) screen = QGuiApplication::primaryScreen();
    if (!screen) return QPoint(100, 100);

    const QRect avail = screen->availableGeometry();
    const QRect full = screen->geometry();

    if (forEdgeDock) {
        switch (m_settings->edgeDockSide()) {
        case EdgeDockSide::Left:
            return QPoint(full.left() + 4, avail.top() + (avail.height() - height()) / 2);
        case EdgeDockSide::Top:
            return QPoint(avail.left() + (avail.width() - width()) / 2, full.top() + 4);
        case EdgeDockSide::Right:
        default:
            return QPoint(full.right() - width() - 4, avail.top() + (avail.height() - height()) / 2);
        }
    }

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

    const int x = qBound(avail.left() + 8, targetPos.x(), qMax(avail.left() + 8, avail.right() - width() - 8));
    const int y = qBound(avail.top() + 8, targetPos.y(), qMax(avail.top() + 8, avail.bottom() - height() - 8));
    return QPoint(x, y);
}

void MainWindow::applyWindowPosition(bool forEdgeDock)
{
    const QPoint p = computeTargetPos(forEdgeDock);
    WaylandWindowHelper::moveWidget(this, p.x(), p.y(), true, false);
}

void MainWindow::showPopup()
{
    m_windowFadeAnim->stop();
    m_edgeHideTimer.stop();
    m_hidingAnimated = false;

    const bool dockMode = m_openedFromEdge || m_settings->edgeDockEnabled();
    m_openedFromEdge = false;

    if (!isVisible()) {
        const quint64 active = X11Helper::activeWindowId();
        if (active != 0 && active != static_cast<quint64>(winId())) {
            m_prevWindowId = active;
            m_prevAppClass = X11Helper::windowAppClass(active);
        }
    }

    if (m_settings->clearSearchOnShow()) {
        m_searchInput->blockSignals(true);
        m_searchInput->clear();
        m_searchInput->blockSignals(false);
    }
    m_clipboard->syncCurrentClipboard();
    refreshList();

    if (m_edgeHandle) m_edgeHandle->hide();

    const qreal targetOp = m_settings->windowOpacity() / 100.0;
    if (m_settings->animationsEnabled() && !isVisible()) {
        setWindowOpacity(0.0);
        show();
        applyWindowPosition(dockMode);
        raise();
        if (X11Helper::isX11()) activateWindow();
        m_windowFadeAnim->setDuration(150);
        m_windowFadeAnim->setStartValue(0.0);
        m_windowFadeAnim->setEndValue(targetOp);
        m_windowFadeAnim->start();
    } else {
        setWindowOpacity(targetOp);
        show();
        applyWindowPosition(dockMode);
        raise();
        if (X11Helper::isX11()) activateWindow();
    }
    m_searchInput->setFocus();
}

void MainWindow::hidePopup()
{
    m_hoverTimer.stop();
    m_edgeHideTimer.stop();
    if (m_previewPopup) m_previewPopup->hidePreview();

    if (!isVisible()) {
        syncEdgeDockHandle();
        return;
    }

    m_windowFadeAnim->stop();
    if (m_settings->animationsEnabled()) {
        m_hidingAnimated = true;
        m_windowFadeAnim->setDuration(105);
        m_windowFadeAnim->setStartValue(windowOpacity());
        m_windowFadeAnim->setEndValue(0.0);
        m_windowFadeAnim->start();
    } else {
        m_hidingAnimated = false;
        QWidget::hide();
        syncEdgeDockHandle();
    }
}

void MainWindow::togglePopup()
{
    if (isVisible() && !m_hidingAnimated) {
        hidePopup();
    } else {
        showPopup();
    }
}

void MainWindow::executeMouseAction(MouseAction action, int row)
{
    const ClipItem *item = m_model->itemAt(row);
    if (!item) return;

    switch (action) {
    case MouseAction::Copy:
        pasteRow(row, false, false);
        break;
    case MouseAction::CopyPlainText:
        pasteRow(row, true, false);
        break;
    case MouseAction::OpenDetail:
        openDetailForRow(row);
        break;
    case MouseAction::TogglePin: {
        const bool wasPinned = item->pinned;
        m_db->togglePin(item->id);
        showToast(wasPinned ? QStringLiteral("已取消置顶") : QStringLiteral("✓ 已置顶"), 1100);
        break;
    }
    case MouseAction::ToggleFavorite: {
        const bool wasFav = item->favorite;
        m_db->toggleFavorite(item->id);
        showToast(wasFav ? QStringLiteral("已取消收藏") : QStringLiteral("★ 已加入收藏"), 1100);
        break;
    }
    case MouseAction::Delete:
        m_db->deleteClip(item->id);
        showToast(QStringLiteral("已删除条目"), 1100);
        break;
    case MouseAction::SelectOnly:
        m_listView->setCurrentIndex(m_model->index(row, 0));
        break;
    case MouseAction::None:
    default:
        break;
    }
}

void MainWindow::pasteRow(int row, bool plainTextOnly, bool copyOnly)
{
    const ClipItem *item = m_model->itemAt(row);
    if (!item) return;

    m_hoverTimer.stop();
    if (m_previewPopup) m_previewPopup->hidePreview();

    const ClipItem itemCopy = *item;
    if (!m_clipboard->applyToClipboard(itemCopy, plainTextOnly)) {
        return;
    }

    if (m_settings->soundEnabled()) {
        SoundPlayer::play(SoundPlayer::Tone::Copy);
    }

    const bool shouldHide = m_settings->hideAfterCopy() && !m_keepOpen;
    const bool shouldAutoPaste = X11Helper::isX11() && !copyOnly && m_settings->autoPaste() && shouldHide;

    if (shouldHide) {
        if (X11Helper::isX11()) {
            hidePopup();
        } else {
            QTimer::singleShot(70, this, [this]() {
                if (!m_keepOpen && m_settings->hideAfterCopy()) {
                    hidePopup();
                }
            });
        }
    } else {
        showToast(plainTextOnly ? QStringLiteral("✓ 已复制纯文本，按 Ctrl+V 粘贴")
                                : QStringLiteral("✓ 已复制到剪贴板，按 Ctrl+V 粘贴"), 1500);
    }

    if (shouldAutoPaste && m_prevWindowId != 0) {
        const quint64 targetWin = m_prevWindowId;
        const bool isTerm = X11Helper::isTerminalApp(m_prevAppClass);
        X11Helper::activateWindow(targetWin);
        QTimer::singleShot(120, this, [isTerm]() {
            X11Helper::sendPasteShortcut(isTerm);
        });
    }
}

void MainWindow::openDetailForRow(int row)
{
    const ClipItem *item = m_model->itemAt(row);
    if (!item) return;

    m_hoverTimer.stop();
    m_edgeHideTimer.stop();
    if (m_previewPopup) m_previewPopup->hidePreview();

    ClipItem freshItem;
    if (!m_db->getClipById(item->id, freshItem)) {
        freshItem = *item;
    }

    m_inModalDialog = true;
    ClipDetailDialog dlg(freshItem, m_db, m_clipboard, getThemePalette(m_settings->themePreset()), this);
    const int ret = dlg.exec();
    m_inModalDialog = false;

    if (ret == QDialog::Accepted) {
        showToast(QStringLiteral("✓ 条目修改已保存"), 1300);
    }
}

void MainWindow::togglePreviewForRow(int row)
{
    if (!m_previewPopup) return;
    if (m_previewPopup->isVisible()) {
        m_previewPopup->hidePreview();
        return;
    }
    const ClipItem *item = m_model->itemAt(row);
    if (!item) return;
    const QRect vr = m_listView->visualRect(m_model->index(row, 0));
    const QPoint gpos = m_listView->viewport()->mapToGlobal(vr.center());
    m_previewPopup->showForItem(*item, frameGeometry(), gpos, m_settings->animationsEnabled());
}

void MainWindow::onHoverPreviewTimeout()
{
    if (!isVisible() || m_inModalDialog || !m_settings->hoverPreviewEnabled()) return;
    if (m_hoverRow < 0 || m_hoverRow >= m_model->rowCount()) return;
    const ClipItem *item = m_model->itemAt(m_hoverRow);
    if (!item) return;
    m_previewPopup->showForItem(*item, frameGeometry(), m_hoverGlobalPos, m_settings->animationsEnabled());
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

    if (m_previewPopup && m_previewPopup->isVisible()) {
        if (const ClipItem *item = m_model->itemAt(row)) {
            const QRect vr = m_listView->visualRect(nextIdx);
            m_previewPopup->showForItem(*item, frameGeometry(),
                                        m_listView->viewport()->mapToGlobal(vr.center()), false);
        }
    }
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
    if (m_previewPopup) m_previewPopup->hidePreview();
    refreshList();
    m_searchInput->setFocus();
}

void MainWindow::onTagFilterChanged(int index)
{
    m_tagFilter = (index >= 0) ? m_tagFilterCombo->itemData(index).toString() : QString();
    if (m_previewPopup) m_previewPopup->hidePreview();
    refreshList();
    m_searchInput->setFocus();
}

void MainWindow::onClearHistory()
{
    m_hoverTimer.stop();
    m_edgeHideTimer.stop();
    if (m_previewPopup) m_previewPopup->hidePreview();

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
        showToast(QStringLiteral("✓ 已清空非收藏历史"), 1300);
    }
}

void MainWindow::openSettings()
{
    m_hoverTimer.stop();
    m_edgeHideTimer.stop();
    if (m_previewPopup) m_previewPopup->hidePreview();

    m_inModalDialog = true;
    SettingsDialog dlg(m_settings, m_db, m_hotkey, this);
    dlg.exec();
    m_inModalDialog = false;
    syncEdgeDockHandle();
}

void MainWindow::onShowContextMenu(const QPoint &pos)
{
    const QModelIndex idx = m_listView->indexAt(pos);
    if (!idx.isValid()) return;

    const ClipItem *item = m_model->itemAt(idx.row());
    if (!item) return;

    m_hoverTimer.stop();
    m_edgeHideTimer.stop();
    if (m_previewPopup) m_previewPopup->hidePreview();

    const qint64 itemId = item->id;
    const int row = idx.row();
    const bool isPinned = item->pinned;
    const bool isFav = item->favorite;

    QMenu menu(this);
    auto *pasteAct = menu.addAction(X11Helper::isX11() ? QStringLiteral("粘贴") : QStringLiteral("复制到剪贴板"));
    auto *plainAct = menu.addAction(QStringLiteral("纯文本复制"));
    auto *detailAct = menu.addAction(QStringLiteral("查看详情 / 编辑备注与标签 (Ctrl+I)"));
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
    } else if (chosen == detailAct) {
        openDetailForRow(row);
    } else if (chosen == pinAct) {
        m_db->togglePin(itemId);
        showToast(isPinned ? QStringLiteral("已取消置顶") : QStringLiteral("✓ 已置顶"), 1100);
    } else if (chosen == favAct) {
        m_db->toggleFavorite(itemId);
        showToast(isFav ? QStringLiteral("已取消收藏") : QStringLiteral("★ 已加入收藏"), 1100);
    } else if (chosen == delAct) {
        m_db->deleteClip(itemId);
        showToast(QStringLiteral("已删除条目"), 1100);
    }
}

bool MainWindow::event(QEvent *e)
{
    if (e->type() == QEvent::WindowDeactivate) {
        m_hoverTimer.stop();
        if (m_previewPopup) m_previewPopup->hidePreview();
        if (!m_keepOpen && !m_inModalDialog && isVisible() && !m_hidingAnimated) {
            hidePopup();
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
            const int newRow = idx.isValid() ? idx.row() : -1;
            m_delegate->setHoverState(newRow, me->pos());
            m_listView->viewport()->update();

            if (newRow != m_hoverRow) {
                m_hoverRow = newRow;
                m_hoverGlobalPos = me->globalPos();
                if (m_previewPopup) m_previewPopup->hidePreview();
                if (newRow >= 0 && m_settings->hoverPreviewEnabled()) {
                    m_hoverTimer.start();
                } else {
                    m_hoverTimer.stop();
                }
            } else if (newRow >= 0) {
                m_hoverGlobalPos = me->globalPos();
            }
        } else if (e->type() == QEvent::Leave) {
            m_hoverRow = -1;
            m_hoverTimer.stop();
            if (m_previewPopup) m_previewPopup->hidePreview();
            m_delegate->setHoverState(-1, QPoint());
            m_listView->viewport()->update();
        } else if (e->type() == QEvent::MouseButtonDblClick) {
            auto *me = static_cast<QMouseEvent *>(e);
            if (me->button() == Qt::LeftButton) {
                const QModelIndex idx = m_listView->indexAt(me->pos());
                if (idx.isValid()) {
                    executeMouseAction(m_settings->doubleClickAction(), idx.row());
                    return true;
                }
            }
        } else if (e->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(e);
            if (me->button() == Qt::LeftButton) {
                const QModelIndex idx = m_listView->indexAt(me->pos());
                if (idx.isValid()) {
                    const ClipItem *item = m_model->itemAt(idx.row());
                    if (item) {
                        const CardAction act = m_delegate->hitTestAction(m_listView->visualRect(idx), me->pos());
                        if (act == CardAction::Detail) {
                            openDetailForRow(idx.row());
                            return true;
                        }
                        if (act == CardAction::Pin) {
                            executeMouseAction(MouseAction::TogglePin, idx.row());
                            return true;
                        }
                        if (act == CardAction::Favorite) {
                            executeMouseAction(MouseAction::ToggleFavorite, idx.row());
                            return true;
                        }
                        if (act == CardAction::Delete) {
                            executeMouseAction(MouseAction::Delete, idx.row());
                            return true;
                        }
                        if (me->modifiers() & Qt::ShiftModifier) {
                            pasteRow(idx.row(), true, false);
                        } else {
                            executeMouseAction(m_settings->leftClickAction(), idx.row());
                        }
                        return true;
                    }
                }
            } else if (me->button() == Qt::MiddleButton) {
                const QModelIndex idx = m_listView->indexAt(me->pos());
                if (idx.isValid()) {
                    executeMouseAction(m_settings->middleClickAction(), idx.row());
                    return true;
                }
            }
        }
        return false;
    }

    if (watched == m_searchInput && (e->type() == QEvent::FocusIn || e->type() == QEvent::FocusOut)) {
        if (m_searchBox) {
            m_searchBox->setProperty("focused", e->type() == QEvent::FocusIn);
            m_searchBox->style()->unpolish(m_searchBox);
            m_searchBox->style()->polish(m_searchBox);
        }
    }

    if ((watched == m_searchInput || watched == m_listView) && e->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(e);
        const int key = ke->key();
        const Qt::KeyboardModifiers mods = ke->modifiers();

        if (key == Qt::Key_Escape) {
            if (m_previewPopup && m_previewPopup->isVisible()) {
                m_previewPopup->hidePreview();
            } else {
                hidePopup();
            }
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
        if (key == Qt::Key_Space && m_searchInput->text().isEmpty()) {
            const QModelIndex idx = m_listView->currentIndex();
            if (idx.isValid()) {
                togglePreviewForRow(idx.row());
                return true;
            }
        }
        if (key == Qt::Key_I && (mods & Qt::ControlModifier)) {
            const QModelIndex idx = m_listView->currentIndex();
            if (idx.isValid()) {
                openDetailForRow(idx.row());
                return true;
            }
        }
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            const QModelIndex idx = m_listView->currentIndex();
            if (idx.isValid()) {
                const bool plainOnly = (mods & (Qt::ShiftModifier | Qt::ControlModifier)) != 0;
                pasteRow(idx.row(), plainOnly, false);
            }
            return true;
        }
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
                executeMouseAction(MouseAction::Delete, idx.row());
                return true;
            }
        }
    }

    return QWidget::eventFilter(watched, e);
}

void MainWindow::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton && m_headerBar->rect().contains(m_headerBar->mapFrom(this, e->pos()))) {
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
        const QPoint target = e->globalPos() - m_dragOffset;
        WaylandWindowHelper::moveWidget(this, target.x(), target.y(), true, false);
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
    updateEmptyState();
    if (isVisible()) {
        m_settings->setLastWindowSize(size());
    }
}

} // namespace qclip
