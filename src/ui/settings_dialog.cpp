#include "ui/settings_dialog.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/global_hotkey.h"
#include "platform/sound_player.h"
#include "platform/wayland_window_helper.h"
#include "platform/x11_helper.h"
#include "ui/app_icon.h"
#include "ui/icons.h"
#include "ui/modern_controls.h"
#include "ui/theme.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace qclip {

namespace {

class ThemePreviewCard : public QAbstractButton {
public:
    explicit ThemePreviewCard(const ThemeInfo &info, QWidget *parent = nullptr)
        : QAbstractButton(parent)
        , m_info(info)
    {
        setCheckable(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(86);
        setMinimumWidth(128);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const QRectF r = rect().adjusted(1.5, 1.5, -1.5, -1.5);
        const bool checked = isChecked();
        const QColor border = checked ? m_info.previewAccent : (m_info.dark ? QColor("#334155") : QColor("#CBD5E1"));

        p.setPen(QPen(border, checked ? 2.2 : 1.0));
        p.setBrush(m_info.previewBg);
        p.drawRoundedRect(r, 10.0, 10.0);

        p.setPen(Qt::NoPen);
        p.setBrush(m_info.previewCard);
        p.drawRoundedRect(QRectF(r.left() + 10, r.top() + 10, r.width() - 20, 11), 4.0, 4.0);

        const QRectF miniCard(r.left() + 10, r.top() + 26, r.width() - 20, 26);
        p.setBrush(m_info.previewCard);
        p.drawRoundedRect(miniCard, 5.0, 5.0);
        p.setBrush(m_info.previewAccent);
        p.drawRoundedRect(QRectF(miniCard.left() + 4, miniCard.top() + 5, 3, miniCard.height() - 10), 1.5, 1.5);

        QColor lineCol = m_info.dark ? QColor(255, 255, 255, 70) : QColor(15, 23, 42, 45);
        p.setBrush(lineCol);
        p.drawRoundedRect(QRectF(miniCard.left() + 12, miniCard.top() + 7, miniCard.width() * 0.55, 4), 2.0, 2.0);
        p.drawRoundedRect(QRectF(miniCard.left() + 12, miniCard.top() + 15, miniCard.width() * 0.35, 3.5), 1.8, 1.8);

        QFont f = font();
        f.setPixelSize(12);
        f.setBold(checked);
        p.setFont(f);
        p.setPen(m_info.dark ? QColor("#F1F5F9") : QColor("#182030"));
        p.drawText(QRectF(r.left() + 10, r.bottom() - 24, r.width() - 32, 18),
                   Qt::AlignLeft | Qt::AlignVCenter, m_info.name);

        if (checked) {
            const QRectF badge(r.right() - 24, r.bottom() - 23, 16, 16);
            p.setPen(Qt::NoPen);
            p.setBrush(m_info.previewAccent);
            p.drawEllipse(badge);
            const QColor checkCol = (m_info.dark && m_info.previewAccent.lightness() > 165) ? QColor("#0B1220") : QColor("#FFFFFF");
            p.drawPixmap(QPointF(badge.left() + 2, badge.top() + 2),
                         renderVectorPixmap(VectorIcon::Check, 12, checkCol, 2.1));
        }
    }

private:
    ThemeInfo m_info;
};

} // namespace

SettingsDialog::SettingsDialog(Settings *settings,
                               Database *db,
                               GlobalHotkey *hotkey,
                               QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_db(db)
    , m_hotkey(hotkey)
{
    setWindowTitle(QStringLiteral("QClip 设置中心"));
    setWindowIcon(createAppIcon(64));
    resize(780, 580);
    setMinimumSize(700, 500);

    auto *rootLay = new QHBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    // ===== Left Sidebar (NoFocus -> zero blue focus outline!) =====
    auto *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebarPanel");
    sidebar->setFixedWidth(192);
    auto *sideLay = new QVBoxLayout(sidebar);
    sideLay->setContentsMargins(12, 18, 12, 14);
    sideLay->setSpacing(14);

    auto *brandRow = new QHBoxLayout();
    brandRow->setContentsMargins(6, 0, 4, 0);
    brandRow->setSpacing(10);
    auto *brandIcon = new QLabel(sidebar);
    brandIcon->setPixmap(createAppPixmap(28, 2.0));
    brandIcon->setFixedSize(28, 28);
    brandRow->addWidget(brandIcon);

    auto *brandTextCol = new QVBoxLayout();
    brandTextCol->setContentsMargins(0, 0, 0, 0);
    brandTextCol->setSpacing(1);
    auto *brandTitle = new QLabel("QClip", sidebar);
    brandTitle->setObjectName("sectionTitle");
    auto *brandSub = new QLabel(QStringLiteral("设置中心"), sidebar);
    brandSub->setObjectName("rowSubtitle");
    brandTextCol->addWidget(brandTitle);
    brandTextCol->addWidget(brandSub);
    brandRow->addLayout(brandTextCol, 1);
    sideLay->addLayout(brandRow);

    auto *navCol = new QVBoxLayout();
    navCol->setContentsMargins(0, 4, 0, 0);
    navCol->setSpacing(4);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    const QStringList navLabels = {
        QStringLiteral("  常规与热键"),
        QStringLiteral("  外观与背景"),
        QStringLiteral("  交互与音效"),
        QStringLiteral("  监听与隐私"),
        QStringLiteral("  数据与备份"),
        QStringLiteral("  关于与速查")
    };

    for (int i = 0; i < navLabels.size(); ++i) {
        auto *btn = new QPushButton(navLabels.at(i), sidebar);
        btn->setObjectName("navBtn");
        btn->setCheckable(true);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(38);
        btn->setIconSize(QSize(16, 16));
        if (i == 0) btn->setChecked(true);
        m_navGroup->addButton(btn, i);
        m_navButtons.append(btn);
        navCol->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            m_pages->setCurrentIndex(i);
            updateNavIcons();
            if (i == 4) refreshStats();
        });
    }
    sideLay->addLayout(navCol);
    sideLay->addStretch();

    auto *verPill = new QLabel(QString("v%1 · ARM64").arg(QCLIP_VERSION), sidebar);
    verPill->setObjectName("versionPill");
    verPill->setAlignment(Qt::AlignCenter);
    sideLay->addWidget(verPill);

    rootLay->addWidget(sidebar);

    // ===== Right Content Column =====
    auto *rightCol = new QVBoxLayout();
    rightCol->setContentsMargins(24, 20, 24, 16);
    rightCol->setSpacing(14);

    m_pages = new QStackedWidget(this);
    m_pages->addWidget(wrapScrollPage(buildGeneralPage()));
    m_pages->addWidget(wrapScrollPage(buildAppearancePage()));
    m_pages->addWidget(wrapScrollPage(buildInteractionPage()));
    m_pages->addWidget(wrapScrollPage(buildPrivacyPage()));
    m_pages->addWidget(wrapScrollPage(buildDataPage()));
    m_pages->addWidget(wrapScrollPage(buildAboutPage()));
    rightCol->addWidget(m_pages, 1);

    auto *footer = new QHBoxLayout();
    footer->setContentsMargins(0, 4, 0, 0);
    footer->addStretch();
    auto *doneBtn = new QPushButton(QStringLiteral("保存并关闭"), this);
    doneBtn->setObjectName("primaryBtn");
    doneBtn->setFocusPolicy(Qt::NoFocus);
    doneBtn->setCursor(Qt::PointingHandCursor);
    connect(doneBtn, &QPushButton::clicked, this, &SettingsDialog::onApplyAndClose);
    footer->addWidget(doneBtn);
    rightCol->addLayout(footer);

    rootLay->addLayout(rightCol, 1);

    applyDialogTheme();
    refreshStats();
}

QWidget *SettingsDialog::wrapScrollPage(QWidget *content)
{
    auto *scroll = new QScrollArea(this);
    scroll->setObjectName("settingsScroll");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    content->setObjectName("settingsScrollContent");
    scroll->setWidget(content);
    return scroll;
}

QWidget *SettingsDialog::makeSettingRow(const QString &title, const QString &subtitle, QWidget *control, QWidget *parent)
{
    auto *row = new QWidget(parent);
    auto *lay = new QHBoxLayout(row);
    lay->setContentsMargins(16, 12, 16, 12);
    lay->setSpacing(14);

    auto *textCol = new QVBoxLayout();
    textCol->setContentsMargins(0, 0, 0, 0);
    textCol->setSpacing(2);
    auto *tLbl = new QLabel(title, row);
    tLbl->setObjectName("rowTitle");
    textCol->addWidget(tLbl);
    if (!subtitle.isEmpty()) {
        auto *sLbl = new QLabel(subtitle, row);
        sLbl->setObjectName("rowSubtitle");
        sLbl->setWordWrap(true);
        textCol->addWidget(sLbl);
    }

    lay->addLayout(textCol, 1);
    lay->addWidget(control, 0, Qt::AlignRight | Qt::AlignVCenter);
    return row;
}

QWidget *SettingsDialog::makeDivider(QWidget *parent)
{
    auto *div = new QFrame(parent);
    div->setObjectName("rowDivider");
    return div;
}

QComboBox *SettingsDialog::makeMouseActionCombo(QWidget *parent, bool includeSelectOnly)
{
    auto *cb = new QComboBox(parent);
    cb->setMinimumWidth(148);
    cb->addItem(QStringLiteral("复制到剪贴板"), static_cast<int>(MouseAction::Copy));
    cb->addItem(QStringLiteral("纯文本复制"), static_cast<int>(MouseAction::CopyPlainText));
    cb->addItem(QStringLiteral("打开详情与编辑"), static_cast<int>(MouseAction::OpenDetail));
    cb->addItem(QStringLiteral("置顶 / 取消置顶"), static_cast<int>(MouseAction::TogglePin));
    cb->addItem(QStringLiteral("收藏 / 取消收藏"), static_cast<int>(MouseAction::ToggleFavorite));
    cb->addItem(QStringLiteral("删除条目"), static_cast<int>(MouseAction::Delete));
    if (includeSelectOnly) {
        cb->addItem(QStringLiteral("仅选中（不复制）"), static_cast<int>(MouseAction::SelectOnly));
    }
    cb->addItem(QStringLiteral("无操作"), static_cast<int>(MouseAction::None));
    return cb;
}

void SettingsDialog::updateNavIcons()
{
    const ThemePalette pal = getThemePalette(m_settings->themePreset());
    const QColor activeFg = (pal.dark && pal.accent.lightness() > 165) ? QColor("#0B1220") : QColor("#FFFFFF");
    const VectorIcon icons[6] = {
        VectorIcon::Keyboard,
        VectorIcon::Sparkles,
        VectorIcon::Sliders,
        VectorIcon::Shield,
        VectorIcon::Database,
        VectorIcon::Info
    };
    for (int i = 0; i < m_navButtons.size() && i < 6; ++i) {
        const bool active = m_navButtons.at(i)->isChecked();
        m_navButtons.at(i)->setIcon(makeVectorIcon(icons[i], 16, active ? activeFg : pal.textSecondary));
    }
}

void SettingsDialog::applyDialogTheme()
{
    const ThemePalette pal = getThemePalette(m_settings->themePreset());
    setStyleSheet(buildDialogStyleSheet(pal));
    updateNavIcons();

    for (SegmentedControl *seg : {m_popupSegment, m_edgeSideSegment, m_densitySegment}) {
        if (seg) seg->setPaletteColors(pal);
    }
    for (ToggleSwitch *sw : {m_edgeDockSwitch, m_autostartSwitch, m_animationsSwitch, m_hoverPreviewSwitch,
                             m_hideAfterCopySwitch, m_moveToTopSwitch, m_clearSearchSwitch, m_autoPasteSwitch,
                             m_soundSwitch, m_toastSwitch, m_captureTextSwitch, m_captureHtmlSwitch,
                             m_captureImagesSwitch, m_captureFilesSwitch}) {
        if (sw) sw->setPaletteColors(pal);
    }
    for (NumberStepper *st : {m_edgeHideDelayStepper, m_radiusStepper, m_fontSizeStepper,
                              m_maxHistoryStepper, m_maxImageMBStepper}) {
        if (st) st->setPaletteColors(pal);
    }

    if (m_pickBgBtn) m_pickBgBtn->setIcon(makeVectorIcon(VectorIcon::Image, 14, pal.textPrimary));
    if (m_testSoundBtn) m_testSoundBtn->setIcon(makeVectorIcon(VectorIcon::Volume, 14, pal.textPrimary));
    if (m_openDirBtn) m_openDirBtn->setIcon(makeVectorIcon(VectorIcon::Folder, 14, pal.textPrimary));
    if (m_exportBtn) m_exportBtn->setIcon(makeVectorIcon(VectorIcon::Upload, 14, pal.textPrimary));
    if (m_importBtn) m_importBtn->setIcon(makeVectorIcon(VectorIcon::Download, 14, pal.textPrimary));
}

QWidget *SettingsDialog::buildGeneralPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("常规、热键与贴边隐藏"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *card = new QFrame(page);
    card->setObjectName("cardFrame");
    auto *cLay = new QVBoxLayout(card);
    cLay->setContentsMargins(0, 4, 0, 4);
    cLay->setSpacing(0);

    m_hotkeyCombo = new QComboBox(card);
    m_hotkeyCombo->setEditable(true);
    m_hotkeyCombo->setMinimumWidth(168);
    m_hotkeyCombo->addItems({"Alt+V", "Ctrl+Shift+V", "Ctrl+Alt+V", "Super+V", "Alt+`", "Ctrl+Alt+C"});
    m_hotkeyCombo->setCurrentText(m_settings->hotkey());
    const QString hkSub = QStringLiteral("热键后端：%1 · 会话：%2")
        .arg(m_hotkey ? m_hotkey->backendName() : QStringLiteral("未激活"),
             X11Helper::isX11() ? QStringLiteral("X11") : QStringLiteral("Wayland"));
    cLay->addWidget(makeSettingRow(QStringLiteral("全局呼出快捷键"), hkSub, m_hotkeyCombo, card));
    cLay->addWidget(makeDivider(card));

    m_popupSegment = new SegmentedControl(card);
    m_popupSegment->setOptions({
        {QStringLiteral("跟随光标"), static_cast<int>(PopupMode::Cursor)},
        {QStringLiteral("屏幕居中"), static_cast<int>(PopupMode::Center)},
        {QStringLiteral("记住位置"), static_cast<int>(PopupMode::RememberLast)}
    });
    m_popupSegment->setCurrentData(static_cast<int>(m_settings->popupMode()));
    m_popupSegment->setMinimumWidth(240);
    cLay->addWidget(makeSettingRow(QStringLiteral("窗口弹出位置"), QStringLiteral("关闭贴边模式时，快捷键呼出的默认位置"), m_popupSegment, card));
    cLay->addWidget(makeDivider(card));

    m_autostartSwitch = new ToggleSwitch(card);
    m_autostartSwitch->setChecked(m_settings->autostart());
    cLay->addWidget(makeSettingRow(QStringLiteral("开机自动启动"), QStringLiteral("登录系统后自动在后台托盘静默运行"), m_autostartSwitch, card));
    lay->addWidget(card);

    // Edge Auto-Hide Dock card
    auto *edgeCard = new QFrame(page);
    edgeCard->setObjectName("cardFrame");
    auto *eLay = new QVBoxLayout(edgeCard);
    eLay->setContentsMargins(0, 4, 0, 4);
    eLay->setSpacing(0);

    m_edgeDockSwitch = new ToggleSwitch(edgeCard);
    m_edgeDockSwitch->setChecked(m_settings->edgeDockEnabled());
    connect(m_edgeDockSwitch, &ToggleSwitch::toggled, this, [this](bool on) {
        m_settings->setEdgeDockEnabled(on);
    });
    const QString edgeSub = (X11Helper::isX11() || WaylandWindowHelper::isPlasmaShellAvailable())
        ? QStringLiteral("隐藏时在屏幕边缘保留柔和唤醒细条，鼠标滑到边缘自动弹出，移开自动收回")
        : QStringLiteral("当前桌面未开放边缘定位协议，将仅在窗口呼出后自动收起");
    eLay->addWidget(makeSettingRow(QStringLiteral("启用贴边自动隐藏"), edgeSub, m_edgeDockSwitch, edgeCard));
    eLay->addWidget(makeDivider(edgeCard));

    m_edgeSideSegment = new SegmentedControl(edgeCard);
    m_edgeSideSegment->setOptions({
        {QStringLiteral("屏幕左侧"), static_cast<int>(EdgeDockSide::Left)},
        {QStringLiteral("屏幕顶部"), static_cast<int>(EdgeDockSide::Top)},
        {QStringLiteral("屏幕右侧"), static_cast<int>(EdgeDockSide::Right)}
    });
    m_edgeSideSegment->setCurrentData(static_cast<int>(m_settings->edgeDockSide()));
    m_edgeSideSegment->setMinimumWidth(240);
    connect(m_edgeSideSegment, &SegmentedControl::currentDataChanged, this, [this](int val) {
        m_settings->setEdgeDockSide(static_cast<EdgeDockSide>(val));
    });
    eLay->addWidget(makeSettingRow(QStringLiteral("贴边停靠方向"), QStringLiteral("选择边缘唤醒条与主面板停靠的屏幕边缘"), m_edgeSideSegment, edgeCard));
    eLay->addWidget(makeDivider(edgeCard));

    m_edgeHideDelayStepper = new NumberStepper(100, 2000, 100, QStringLiteral("ms"), edgeCard);
    m_edgeHideDelayStepper->setValue(m_settings->edgeHideDelayMs());
    eLay->addWidget(makeSettingRow(QStringLiteral("移出后自动收回延迟"), QStringLiteral("防止鼠标短暂划出窗口时误收起"), m_edgeHideDelayStepper, edgeCard));

    lay->addWidget(edgeCard);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildAppearancePage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("外观、背景图片与动画"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    // 5 Theme Preview Cards
    auto *themeCard = new QFrame(page);
    themeCard->setObjectName("cardFrame");
    auto *tLay = new QVBoxLayout(themeCard);
    tLay->setContentsMargins(16, 14, 16, 14);
    tLay->setSpacing(10);

    auto *tTitle = new QLabel(QStringLiteral("主题配色方案"), themeCard);
    tTitle->setObjectName("rowTitle");
    auto *tSub = new QLabel(QStringLiteral("点击卡片即时切换并预览效果"), themeCard);
    tSub->setObjectName("rowSubtitle");
    tLay->addWidget(tTitle);
    tLay->addWidget(tSub);

    auto *grid = new QGridLayout();
    grid->setSpacing(10);
    m_themeGroup = new QButtonGroup(this);
    m_themeGroup->setExclusive(true);

    const QList<ThemeInfo> themes = availableThemes();
    for (int i = 0; i < themes.size(); ++i) {
        const ThemeInfo &ti = themes.at(i);
        auto *cardBtn = new ThemePreviewCard(ti, themeCard);
        if (m_settings->themePreset() == ti.id) cardBtn->setChecked(true);
        connect(cardBtn, &QAbstractButton::clicked, this, [this, id = ti.id]() {
            m_settings->setThemePreset(id);
            applyDialogTheme();
        });
        m_themeGroup->addButton(cardBtn, i);
        grid->addWidget(cardBtn, i / 3, i % 3);
    }
    tLay->addLayout(grid);
    lay->addWidget(themeCard);

    // Custom Background Image Card
    auto *bgCard = new QFrame(page);
    bgCard->setObjectName("cardFrame");
    auto *bLay = new QVBoxLayout(bgCard);
    bLay->setContentsMargins(0, 4, 0, 4);
    bLay->setSpacing(0);

    auto *bgCtrl = new QWidget(bgCard);
    auto *bgBtns = new QHBoxLayout(bgCtrl);
    bgBtns->setContentsMargins(0, 0, 0, 0);
    bgBtns->setSpacing(6);
    m_pickBgBtn = new QPushButton(QStringLiteral(" 选择图片"), bgCtrl);
    m_pickBgBtn->setFocusPolicy(Qt::NoFocus);
    m_pickBgBtn->setIconSize(QSize(14, 14));
    m_pickBgBtn->setCursor(Qt::PointingHandCursor);
    connect(m_pickBgBtn, &QPushButton::clicked, this, &SettingsDialog::onChooseBgImage);
    m_clearBgBtn = new QPushButton(QStringLiteral("清除"), bgCtrl);
    m_clearBgBtn->setFocusPolicy(Qt::NoFocus);
    m_clearBgBtn->setCursor(Qt::PointingHandCursor);
    connect(m_clearBgBtn, &QPushButton::clicked, this, &SettingsDialog::onClearBgImage);
    bgBtns->addWidget(m_pickBgBtn);
    bgBtns->addWidget(m_clearBgBtn);

    const QString curBg = m_settings->backgroundImagePath().isEmpty()
        ? QStringLiteral("未设置自定义背景图片")
        : QFileInfo(m_settings->backgroundImagePath()).fileName();
    auto *bgRowWidget = makeSettingRow(QStringLiteral("自定义窗口背景图"), curBg, bgCtrl, bgCard);
    m_bgPathLabel = bgRowWidget->findChild<QLabel *>("rowSubtitle");
    bLay->addWidget(bgRowWidget);
    bLay->addWidget(makeDivider(bgCard));

    auto *bgOpWrap = new QWidget(bgCard);
    auto *bgOpRow = new QHBoxLayout(bgOpWrap);
    bgOpRow->setContentsMargins(0, 0, 0, 0);
    bgOpRow->setSpacing(10);
    m_bgOpacitySlider = new QSlider(Qt::Horizontal, bgOpWrap);
    m_bgOpacitySlider->setRange(10, 90);
    m_bgOpacitySlider->setFixedWidth(150);
    m_bgOpacitySlider->setValue(m_settings->backgroundImageOpacity());
    m_bgOpacityValLabel = new QLabel(QString("%1%").arg(m_settings->backgroundImageOpacity()), bgOpWrap);
    m_bgOpacityValLabel->setObjectName("versionPill");
    m_bgOpacityValLabel->setFixedWidth(48);
    m_bgOpacityValLabel->setAlignment(Qt::AlignCenter);
    connect(m_bgOpacitySlider, &QSlider::valueChanged, this, [this](int val) {
        m_bgOpacityValLabel->setText(QString("%1%").arg(val));
        m_settings->setBackgroundImageOpacity(val);
    });
    bgOpRow->addWidget(m_bgOpacitySlider);
    bgOpRow->addWidget(m_bgOpacityValLabel);
    bLay->addWidget(makeSettingRow(QStringLiteral("背景图片可见度"), QStringLiteral("调节背景图透明度，兼顾美观与文字清晰度"), bgOpWrap, bgCard));
    lay->addWidget(bgCard);

    // Fine appearance options
    auto *optCard = new QFrame(page);
    optCard->setObjectName("cardFrame");
    auto *oLay = new QVBoxLayout(optCard);
    oLay->setContentsMargins(0, 4, 0, 4);
    oLay->setSpacing(0);

    auto *opWrap = new QWidget(optCard);
    auto *opRow = new QHBoxLayout(opWrap);
    opRow->setContentsMargins(0, 0, 0, 0);
    opRow->setSpacing(10);
    m_opacitySlider = new QSlider(Qt::Horizontal, opWrap);
    m_opacitySlider->setRange(65, 100);
    m_opacitySlider->setFixedWidth(150);
    m_opacitySlider->setValue(m_settings->windowOpacity());
    m_opacityValLabel = new QLabel(QString("%1%").arg(m_settings->windowOpacity()), opWrap);
    m_opacityValLabel->setObjectName("versionPill");
    m_opacityValLabel->setFixedWidth(48);
    m_opacityValLabel->setAlignment(Qt::AlignCenter);
    connect(m_opacitySlider, &QSlider::valueChanged, this, [this](int val) {
        m_opacityValLabel->setText(QString("%1%").arg(val));
        m_settings->setWindowOpacity(val);
    });
    opRow->addWidget(m_opacitySlider);
    opRow->addWidget(m_opacityValLabel);
    oLay->addWidget(makeSettingRow(QStringLiteral("窗口整体不透明度"), QStringLiteral("实时调节主弹窗整体透明程度"), opWrap, optCard));
    oLay->addWidget(makeDivider(optCard));

    m_radiusStepper = new NumberStepper(0, 20, 2, QStringLiteral("px"), optCard);
    m_radiusStepper->setValue(m_settings->windowRadius());
    connect(m_radiusStepper, &NumberStepper::valueChanged, m_settings, &Settings::setWindowRadius);
    oLay->addWidget(makeSettingRow(QStringLiteral("窗口圆角半径"), QStringLiteral("自由调整外框圆角弧度（0px 为直角）"), m_radiusStepper, optCard));
    oLay->addWidget(makeDivider(optCard));

    m_fontSizeStepper = new NumberStepper(11, 16, 1, QStringLiteral("px"), optCard);
    m_fontSizeStepper->setValue(m_settings->fontSize());
    connect(m_fontSizeStepper, &NumberStepper::valueChanged, m_settings, &Settings::setFontSize);
    oLay->addWidget(makeSettingRow(QStringLiteral("列表正文字号"), QStringLiteral("调整剪贴板预览文字大小"), m_fontSizeStepper, optCard));
    oLay->addWidget(makeDivider(optCard));

    m_densitySegment = new SegmentedControl(optCard);
    m_densitySegment->setOptions({
        {QStringLiteral("紧凑"), static_cast<int>(RowDensity::Compact)},
        {QStringLiteral("舒适"), static_cast<int>(RowDensity::Comfortable)},
        {QStringLiteral("宽松"), static_cast<int>(RowDensity::Spacious)}
    });
    m_densitySegment->setCurrentData(static_cast<int>(m_settings->rowDensity()));
    m_densitySegment->setMinimumWidth(210);
    connect(m_densitySegment, &SegmentedControl::currentDataChanged, this, [this](int val) {
        m_settings->setRowDensity(static_cast<RowDensity>(val));
    });
    oLay->addWidget(makeSettingRow(QStringLiteral("列表行高密度"), QStringLiteral("控制每张卡片的预览行数与缩略图尺寸"), m_densitySegment, optCard));
    oLay->addWidget(makeDivider(optCard));

    m_animationsSwitch = new ToggleSwitch(optCard);
    m_animationsSwitch->setChecked(m_settings->animationsEnabled());
    oLay->addWidget(makeSettingRow(QStringLiteral("界面过渡动画"), QStringLiteral("开启窗口淡入淡出、悬停预览及底部 Toast 动效"), m_animationsSwitch, optCard));
    oLay->addWidget(makeDivider(optCard));

    m_hoverPreviewSwitch = new ToggleSwitch(optCard);
    m_hoverPreviewSwitch->setChecked(m_settings->hoverPreviewEnabled());
    oLay->addWidget(makeSettingRow(QStringLiteral("悬停完整预览"), QStringLiteral("鼠标在条目停留片刻自动弹出高清大图/长文预览（随时可按 Space 触发）"), m_hoverPreviewSwitch, optCard));

    lay->addWidget(optCard);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildInteractionPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("鼠标操作、行为与音效"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    // Mouse bindings card
    auto *mouseCard = new QFrame(page);
    mouseCard->setObjectName("cardFrame");
    auto *mLay = new QVBoxLayout(mouseCard);
    mLay->setContentsMargins(0, 4, 0, 4);
    mLay->setSpacing(0);

    m_leftClickCombo = makeMouseActionCombo(mouseCard, true);
    int idx = m_leftClickCombo->findData(static_cast<int>(m_settings->leftClickAction()));
    if (idx >= 0) m_leftClickCombo->setCurrentIndex(idx);
    mLay->addWidget(makeSettingRow(QStringLiteral("左键单击条目"), QStringLiteral("按住 Shift 单击始终强制纯文本复制"), m_leftClickCombo, mouseCard));
    mLay->addWidget(makeDivider(mouseCard));

    m_doubleClickCombo = makeMouseActionCombo(mouseCard, false);
    idx = m_doubleClickCombo->findData(static_cast<int>(m_settings->doubleClickAction()));
    if (idx >= 0) m_doubleClickCombo->setCurrentIndex(idx);
    mLay->addWidget(makeSettingRow(QStringLiteral("左键双击条目"), QStringLiteral("当单击设为“仅选中”时，双击最适合设为复制或打开详情"), m_doubleClickCombo, mouseCard));
    mLay->addWidget(makeDivider(mouseCard));

    m_middleClickCombo = makeMouseActionCombo(mouseCard, false);
    idx = m_middleClickCombo->findData(static_cast<int>(m_settings->middleClickAction()));
    if (idx >= 0) m_middleClickCombo->setCurrentIndex(idx);
    mLay->addWidget(makeSettingRow(QStringLiteral("鼠标中键点击"), QStringLiteral("一键快速打开详情、置顶、收藏或删除"), m_middleClickCombo, mouseCard));
    lay->addWidget(mouseCard);

    // Behavior & Sound card
    auto *behCard = new QFrame(page);
    behCard->setObjectName("cardFrame");
    auto *bLay = new QVBoxLayout(behCard);
    bLay->setContentsMargins(0, 4, 0, 4);
    bLay->setSpacing(0);

    m_hideAfterCopySwitch = new ToggleSwitch(behCard);
    m_hideAfterCopySwitch->setChecked(m_settings->hideAfterCopy());
    bLay->addWidget(makeSettingRow(QStringLiteral("复制后自动隐藏窗口"), QStringLiteral("点击历史条目完成复制后立即收起主弹窗"), m_hideAfterCopySwitch, behCard));
    bLay->addWidget(makeDivider(behCard));

    m_moveToTopSwitch = new ToggleSwitch(behCard);
    m_moveToTopSwitch->setChecked(m_settings->moveToTopOnCopy());
    bLay->addWidget(makeSettingRow(QStringLiteral("复制历史条目后移至最前"), QStringLiteral("关闭后保持历史记录原有时间顺序不变"), m_moveToTopSwitch, behCard));
    bLay->addWidget(makeDivider(behCard));

    m_clearSearchSwitch = new ToggleSwitch(behCard);
    m_clearSearchSwitch->setChecked(m_settings->clearSearchOnShow());
    bLay->addWidget(makeSettingRow(QStringLiteral("每次呼出自动清空搜索词"), QStringLiteral("关闭后可保留上次未完成的搜索过滤状态"), m_clearSearchSwitch, behCard));
    bLay->addWidget(makeDivider(behCard));

    m_autoPasteSwitch = new ToggleSwitch(behCard);
    m_autoPasteSwitch->setChecked(m_settings->autoPaste());
    m_autoPasteSwitch->setEnabled(X11Helper::isX11());
    bLay->addWidget(makeSettingRow(
        QStringLiteral("选中后自动粘贴（X11）"),
        X11Helper::isX11()
            ? QStringLiteral("自动切回原窗口并发送 Ctrl+V（终端自动发 Ctrl+Shift+V）")
            : QStringLiteral("当前为 Wayland 安全会话，点击复制后请按 Ctrl+V 粘贴"),
        m_autoPasteSwitch, behCard));
    bLay->addWidget(makeDivider(behCard));

    auto *sndWrap = new QWidget(behCard);
    auto *sndRow = new QHBoxLayout(sndWrap);
    sndRow->setContentsMargins(0, 0, 0, 0);
    sndRow->setSpacing(8);
    m_testSoundBtn = new QPushButton(QStringLiteral(" 试听"), sndWrap);
    m_testSoundBtn->setFocusPolicy(Qt::NoFocus);
    m_testSoundBtn->setIconSize(QSize(14, 14));
    m_testSoundBtn->setCursor(Qt::PointingHandCursor);
    connect(m_testSoundBtn, &QPushButton::clicked, this, &SettingsDialog::onTestSound);
    m_soundSwitch = new ToggleSwitch(sndWrap);
    m_soundSwitch->setChecked(m_settings->soundEnabled());
    sndRow->addWidget(m_testSoundBtn);
    sndRow->addWidget(m_soundSwitch);
    bLay->addWidget(makeSettingRow(QStringLiteral("操作与捕获音效"), QStringLiteral("捕获新剪贴板或点击复制时播放轻柔提示音"), sndWrap, behCard));
    bLay->addWidget(makeDivider(behCard));

    m_toastSwitch = new ToggleSwitch(behCard);
    m_toastSwitch->setChecked(m_settings->toastEnabled());
    bLay->addWidget(makeSettingRow(QStringLiteral("底部 Toast 提示条"), QStringLiteral("操作成功时在弹窗底部显示轻量化提示胶囊"), m_toastSwitch, behCard));

    lay->addWidget(behCard);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildPrivacyPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("监听类型与隐私过滤"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    // Type & limit card
    auto *card = new QFrame(page);
    card->setObjectName("cardFrame");
    auto *cLay = new QVBoxLayout(card);
    cLay->setContentsMargins(0, 4, 0, 4);
    cLay->setSpacing(0);

    m_maxHistoryStepper = new NumberStepper(50, 5000, 50, QStringLiteral("条"), card);
    m_maxHistoryStepper->setValue(m_settings->maxHistory());
    cLay->addWidget(makeSettingRow(QStringLiteral("历史记录上限"), QStringLiteral("超限时自动清理最旧的普通条目（置顶与收藏永久保留）"), m_maxHistoryStepper, card));
    cLay->addWidget(makeDivider(card));

    m_captureTextSwitch = new ToggleSwitch(card);
    m_captureTextSwitch->setChecked(m_settings->captureText());
    cLay->addWidget(makeSettingRow(QStringLiteral("监听纯文本、链接与色值"), QStringLiteral("自动识别网页链接和 #HEX 颜色色块"), m_captureTextSwitch, card));
    cLay->addWidget(makeDivider(card));

    m_captureHtmlSwitch = new ToggleSwitch(card);
    m_captureHtmlSwitch->setChecked(m_settings->captureHtml());
    cLay->addWidget(makeSettingRow(QStringLiteral("保留富文本 HTML 格式"), QStringLiteral("关闭后仅保存纯文本，可大幅减小数据库体积"), m_captureHtmlSwitch, card));
    cLay->addWidget(makeDivider(card));

    m_captureImagesSwitch = new ToggleSwitch(card);
    m_captureImagesSwitch->setChecked(m_settings->captureImages());
    cLay->addWidget(makeSettingRow(QStringLiteral("监听图片与截图"), QStringLiteral("自动保存原图并生成高清本地缩略图"), m_captureImagesSwitch, card));
    cLay->addWidget(makeDivider(card));

    m_captureFilesSwitch = new ToggleSwitch(card);
    m_captureFilesSwitch->setChecked(m_settings->captureFiles());
    cLay->addWidget(makeSettingRow(QStringLiteral("监听文件列表"), QStringLiteral("记录从文件管理器复制的文件路径列表"), m_captureFilesSwitch, card));
    cLay->addWidget(makeDivider(card));

    m_maxImageMBStepper = new NumberStepper(1, 100, 5, QStringLiteral("MB"), card);
    m_maxImageMBStepper->setValue(m_settings->maxImageSizeMB());
    cLay->addWidget(makeSettingRow(QStringLiteral("单张图片体积上限"), QStringLiteral("自动忽略超过该体积的超大位图"), m_maxImageMBStepper, card));
    lay->addWidget(card);

    // Privacy blacklist card
    auto *privCard = new QFrame(page);
    privCard->setObjectName("cardFrame");
    auto *pLay = new QVBoxLayout(privCard);
    pLay->setContentsMargins(16, 14, 16, 14);
    pLay->setSpacing(10);

    auto *appLbl = new QLabel(QStringLiteral("隐私应用黑名单（逗号分隔，命中来源应用时不记录）"), privCard);
    appLbl->setObjectName("rowTitle");
    m_appBlacklistEdit = new QLineEdit(m_settings->appBlacklist(), privCard);
    m_appBlacklistEdit->setPlaceholderText(QStringLiteral("例如：keepassxc, bitwarden, 1password"));
    pLay->addWidget(appLbl);
    pLay->addWidget(m_appBlacklistEdit);

    auto *kwLbl = new QLabel(QStringLiteral("敏感关键词过滤（逗号分隔，包含这些词的内容不入库）"), privCard);
    kwLbl->setObjectName("rowTitle");
    m_keywordBlacklistEdit = new QLineEdit(m_settings->keywordBlacklist(), privCard);
    m_keywordBlacklistEdit->setPlaceholderText(QStringLiteral("例如：BEGIN PRIVATE KEY, secret_token, 密码:"));
    pLay->addWidget(kwLbl);
    pLay->addWidget(m_keywordBlacklistEdit);

    lay->addWidget(privCard);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildDataPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("数据统计与备份恢复"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *statsCard = new QFrame(page);
    statsCard->setObjectName("cardFrame");
    auto *sLay = new QVBoxLayout(statsCard);
    sLay->setContentsMargins(16, 16, 16, 16);
    sLay->setSpacing(14);

    auto *tilesRow = new QHBoxLayout();
    tilesRow->setSpacing(10);

    auto makeTile = [&](const QString &label, QLabel *&outVal) {
        auto *tile = new QFrame(statsCard);
        tile->setObjectName("statTile");
        auto *tl = new QVBoxLayout(tile);
        tl->setContentsMargins(12, 10, 12, 10);
        tl->setSpacing(3);
        outVal = new QLabel("0", tile);
        outVal->setStyleSheet("font-size: 20px; font-weight: 700; background: transparent;");
        auto *lbl = new QLabel(label, tile);
        lbl->setObjectName("rowSubtitle");
        tl->addWidget(outVal);
        tl->addWidget(lbl);
        tilesRow->addWidget(tile, 1);
    };

    makeTile(QStringLiteral("总记录"), m_statTotalVal);
    makeTile(QStringLiteral("已收藏"), m_statFavVal);
    makeTile(QStringLiteral("已置顶"), m_statPinVal);
    makeTile(QStringLiteral("图片数"), m_statImgVal);
    sLay->addLayout(tilesRow);

    m_storageDetailLbl = new QLabel(statsCard);
    m_storageDetailLbl->setObjectName("mutedLabel");
    m_storageDetailLbl->setWordWrap(true);
    sLay->addWidget(m_storageDetailLbl);

    auto *actionRow = new QHBoxLayout();
    actionRow->setSpacing(8);
    m_openDirBtn = new QPushButton(QStringLiteral(" 打开数据目录"), statsCard);
    m_openDirBtn->setFocusPolicy(Qt::NoFocus);
    m_openDirBtn->setIconSize(QSize(14, 14));
    m_openDirBtn->setCursor(Qt::PointingHandCursor);
    connect(m_openDirBtn, &QPushButton::clicked, this, &SettingsDialog::onOpenDataDir);

    m_exportBtn = new QPushButton(QStringLiteral(" 导出 JSON 备份"), statsCard);
    m_exportBtn->setFocusPolicy(Qt::NoFocus);
    m_exportBtn->setIconSize(QSize(14, 14));
    m_exportBtn->setCursor(Qt::PointingHandCursor);
    connect(m_exportBtn, &QPushButton::clicked, this, &SettingsDialog::onExportBackup);

    m_importBtn = new QPushButton(QStringLiteral(" 导入 JSON 恢复"), statsCard);
    m_importBtn->setFocusPolicy(Qt::NoFocus);
    m_importBtn->setIconSize(QSize(14, 14));
    m_importBtn->setCursor(Qt::PointingHandCursor);
    connect(m_importBtn, &QPushButton::clicked, this, &SettingsDialog::onImportBackup);

    actionRow->addWidget(m_openDirBtn);
    actionRow->addWidget(m_exportBtn);
    actionRow->addWidget(m_importBtn);
    actionRow->addStretch();
    sLay->addLayout(actionRow);

    auto *dangerRow = new QHBoxLayout();
    dangerRow->setSpacing(8);
    auto *clearNormBtn = new QPushButton(QStringLiteral("清空非收藏历史"), statsCard);
    clearNormBtn->setFocusPolicy(Qt::NoFocus);
    clearNormBtn->setCursor(Qt::PointingHandCursor);
    connect(clearNormBtn, &QPushButton::clicked, this, &SettingsDialog::onClearNormal);
    auto *clearAllBtn = new QPushButton(QStringLiteral("彻底清空全部数据"), statsCard);
    clearAllBtn->setObjectName("dangerBtn");
    clearAllBtn->setFocusPolicy(Qt::NoFocus);
    clearAllBtn->setCursor(Qt::PointingHandCursor);
    connect(clearAllBtn, &QPushButton::clicked, this, &SettingsDialog::onClearAll);
    dangerRow->addWidget(clearNormBtn);
    dangerRow->addWidget(clearAllBtn);
    dangerRow->addStretch();
    sLay->addLayout(dangerRow);

    lay->addWidget(statsCard);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildAboutPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("关于 QClip 与快捷键速查"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *aboutCard = new QFrame(page);
    aboutCard->setObjectName("cardFrame");
    auto *aRow = new QHBoxLayout(aboutCard);
    aRow->setContentsMargins(16, 16, 16, 16);
    aRow->setSpacing(14);

    auto *aboutIcon = new QLabel(aboutCard);
    aboutIcon->setPixmap(createAppPixmap(44, 2.0));
    aboutIcon->setFixedSize(44, 44);
    aRow->addWidget(aboutIcon, 0, Qt::AlignTop);

    auto *aboutLbl = new QLabel(QStringLiteral(
        "<b>QClip v%1</b> — 原生轻量级 Linux / 统信 UOS 20 剪贴板管理器<br>"
        "C++17 · Qt 5 · SQLite WAL · Wayland wlr-data-control / plasma-shell · DDE Keybinding<br>"
        "开源仓库：https://github.com/lilers3269/qclip").arg(QCLIP_VERSION), aboutCard);
    aboutLbl->setObjectName("mutedLabel");
    aboutLbl->setTextFormat(Qt::RichText);
    aboutLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
    aboutLbl->setWordWrap(true);
    aRow->addWidget(aboutLbl, 1);
    lay->addWidget(aboutCard);

    auto *tipsCard = new QFrame(page);
    tipsCard->setObjectName("cardFrame");
    auto *tipsLay = new QVBoxLayout(tipsCard);
    tipsLay->setContentsMargins(16, 14, 16, 14);
    tipsLay->setSpacing(8);

    auto *tipsTitle = new QLabel(QStringLiteral("效率快捷键速查"), tipsCard);
    tipsTitle->setObjectName("rowTitle");
    tipsLay->addWidget(tipsTitle);

    auto *tipsText = new QLabel(QStringLiteral(
        "•  全局热键（默认 Alt+V）或贴边移入：随时呼出 / 收起 QClip\n"
        "•  ↑ / ↓ 切换选中条目，Enter 复制，Shift+Enter 纯文本复制\n"
        "•  1~9（搜索框为空）或 Alt+1~9 快速选用前 9 条记录\n"
        "•  Space 空格键 / 鼠标悬停：弹出完整内容、色值或高清大图预览\n"
        "•  Ctrl+I 或点击卡片右上角 (i)：打开详情，编辑正文、备注与彩色标签\n"
        "•  Delete（搜索框为空）：快速删除当前选中条目\n"
        "•  Esc：先关闭预览浮窗，再隐藏主窗口"), tipsCard);
    tipsText->setObjectName("mutedLabel");
    tipsText->setWordWrap(true);
    tipsLay->addWidget(tipsText);
    lay->addWidget(tipsCard);

    lay->addStretch();
    return page;
}

QString SettingsDialog::formatSize(qint64 bytes)
{
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
}

void SettingsDialog::refreshStats()
{
    if (!m_db) return;
    const StorageStats st = m_db->storageStats();
    if (m_statTotalVal) m_statTotalVal->setText(QString::number(st.totalItems));
    if (m_statFavVal) m_statFavVal->setText(QString::number(st.favoriteItems));
    if (m_statPinVal) m_statPinVal->setText(QString::number(st.pinnedItems));
    if (m_statImgVal) m_statImgVal->setText(QString::number(st.imageItems));
    if (m_storageDetailLbl) {
        m_storageDetailLbl->setText(QStringLiteral("数据库：%1  ·  图片缓存：%2  ·  路径：%3")
            .arg(formatSize(st.dbBytes), formatSize(st.mediaBytes), m_db->dataDir()));
    }
}

void SettingsDialog::onChooseBgImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("选择窗口背景图片"), QString(),
        QStringLiteral("图片文件 (*.png *.jpg *.jpeg *.webp *.bmp)"));
    if (path.isEmpty()) return;
    m_settings->setBackgroundImagePath(path);
    if (m_bgPathLabel) m_bgPathLabel->setText(QFileInfo(path).fileName());
}

void SettingsDialog::onClearBgImage()
{
    m_settings->setBackgroundImagePath(QString());
    if (m_bgPathLabel) m_bgPathLabel->setText(QStringLiteral("未设置自定义背景图片"));
}

void SettingsDialog::onTestSound()
{
    SoundPlayer::play(SoundPlayer::Tone::Copy);
}

void SettingsDialog::onExportBackup()
{
    const QString defName = QString("qclip_backup_%1.json")
        .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmm"));
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出剪贴板备份"), defName, QStringLiteral("JSON 备份 (*.json)"));
    if (path.isEmpty()) return;

    int count = 0;
    if (m_db->exportJson(path, &count)) {
        QMessageBox::information(this, "QClip", QStringLiteral("成功导出 %1 条文本/收藏/标签记录。").arg(count));
    } else {
        QMessageBox::warning(this, "QClip", QStringLiteral("导出失败，请检查目标路径权限。"));
    }
}

void SettingsDialog::onImportBackup()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入剪贴板备份"), QString(), QStringLiteral("JSON 备份 (*.json)"));
    if (path.isEmpty()) return;

    int count = 0;
    if (m_db->importJson(path, &count)) {
        refreshStats();
        QMessageBox::information(this, "QClip", QStringLiteral("成功导入 %1 条记录。").arg(count));
    } else {
        QMessageBox::warning(this, "QClip", QStringLiteral("导入失败，请确认文件为有效的 QClip JSON 备份。"));
    }
}

void SettingsDialog::onClearNormal()
{
    if (QMessageBox::question(this, QStringLiteral("确认清空"),
                              QStringLiteral("清空所有普通历史记录？（已置顶和收藏条目会保留）"),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
        m_db->clearHistory(true);
        refreshStats();
    }
}

void SettingsDialog::onClearAll()
{
    if (QMessageBox::warning(this, QStringLiteral("危险操作"),
                             QStringLiteral("确定彻底清空所有历史、置顶、收藏及缓存图片吗？此操作不可恢复！"),
                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
        m_db->clearHistory(false);
        refreshStats();
    }
}

void SettingsDialog::onOpenDataDir()
{
    if (m_db) QDesktopServices::openUrl(QUrl::fromLocalFile(m_db->dataDir()));
}

void SettingsDialog::onApplyAndClose()
{
    m_settings->setHotkey(m_hotkeyCombo->currentText().trimmed());
    m_settings->setPopupMode(static_cast<PopupMode>(m_popupSegment->currentData()));
    m_settings->setEdgeDockEnabled(m_edgeDockSwitch->isChecked());
    m_settings->setEdgeDockSide(static_cast<EdgeDockSide>(m_edgeSideSegment->currentData()));
    m_settings->setEdgeHideDelayMs(m_edgeHideDelayStepper->value());
    m_settings->setAutostart(m_autostartSwitch->isChecked());

    m_settings->setBackgroundImageOpacity(m_bgOpacitySlider->value());
    m_settings->setWindowOpacity(m_opacitySlider->value());
    m_settings->setWindowRadius(m_radiusStepper->value());
    m_settings->setFontSize(m_fontSizeStepper->value());
    m_settings->setRowDensity(static_cast<RowDensity>(m_densitySegment->currentData()));
    m_settings->setAnimationsEnabled(m_animationsSwitch->isChecked());
    m_settings->setHoverPreviewEnabled(m_hoverPreviewSwitch->isChecked());

    m_settings->setLeftClickAction(static_cast<MouseAction>(m_leftClickCombo->currentData().toInt()));
    m_settings->setDoubleClickAction(static_cast<MouseAction>(m_doubleClickCombo->currentData().toInt()));
    m_settings->setMiddleClickAction(static_cast<MouseAction>(m_middleClickCombo->currentData().toInt()));
    m_settings->setHideAfterCopy(m_hideAfterCopySwitch->isChecked());
    m_settings->setMoveToTopOnCopy(m_moveToTopSwitch->isChecked());
    m_settings->setClearSearchOnShow(m_clearSearchSwitch->isChecked());
    m_settings->setAutoPaste(m_autoPasteSwitch->isChecked());
    m_settings->setSoundEnabled(m_soundSwitch->isChecked());
    m_settings->setToastEnabled(m_toastSwitch->isChecked());

    m_settings->setMaxHistory(m_maxHistoryStepper->value());
    m_settings->setCaptureText(m_captureTextSwitch->isChecked());
    m_settings->setCaptureHtml(m_captureHtmlSwitch->isChecked());
    m_settings->setCaptureImages(m_captureImagesSwitch->isChecked());
    m_settings->setCaptureFiles(m_captureFilesSwitch->isChecked());
    m_settings->setMaxImageSizeMB(m_maxImageMBStepper->value());
    m_settings->setAppBlacklist(m_appBlacklistEdit->text());
    m_settings->setKeywordBlacklist(m_keywordBlacklistEdit->text());

    accept();
}

} // namespace qclip
