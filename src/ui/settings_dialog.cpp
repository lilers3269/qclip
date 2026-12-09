#include "ui/settings_dialog.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/global_hotkey.h"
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
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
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

// Visual miniature UI preview button for selecting a theme preset
class ThemePreviewCard : public QAbstractButton {
public:
    explicit ThemePreviewCard(const ThemeInfo &info, QWidget *parent = nullptr)
        : QAbstractButton(parent)
        , m_info(info)
    {
        setCheckable(true);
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

        // Outer mini-window frame
        p.setPen(QPen(border, checked ? 2.2 : 1.0));
        p.setBrush(m_info.previewBg);
        p.drawRoundedRect(r, 10.0, 10.0);

        // Mini search bar
        p.setPen(Qt::NoPen);
        p.setBrush(m_info.previewCard);
        p.drawRoundedRect(QRectF(r.left() + 10, r.top() + 10, r.width() - 20, 11), 4.0, 4.0);

        // Mini active card with left accent bar
        const QRectF miniCard(r.left() + 10, r.top() + 26, r.width() - 20, 26);
        p.setBrush(m_info.previewCard);
        p.drawRoundedRect(miniCard, 5.0, 5.0);
        p.setBrush(m_info.previewAccent);
        p.drawRoundedRect(QRectF(miniCard.left() + 4, miniCard.top() + 5, 3, miniCard.height() - 10), 1.5, 1.5);

        // Two mini skeleton text lines inside mini card
        QColor lineCol = m_info.dark ? QColor(255, 255, 255, 70) : QColor(15, 23, 42, 45);
        p.setBrush(lineCol);
        p.drawRoundedRect(QRectF(miniCard.left() + 12, miniCard.top() + 7, miniCard.width() * 0.55, 4), 2.0, 2.0);
        p.drawRoundedRect(QRectF(miniCard.left() + 12, miniCard.top() + 15, miniCard.width() * 0.35, 3.5), 1.8, 1.8);

        // Theme title at bottom
        QFont f = font();
        f.setPixelSize(12);
        f.setBold(checked);
        p.setFont(f);
        p.setPen(m_info.dark ? QColor("#F1F5F9") : QColor("#182030"));
        p.drawText(QRectF(r.left() + 10, r.bottom() - 24, r.width() - 32, 18),
                   Qt::AlignLeft | Qt::AlignVCenter, m_info.name);

        // Checked badge at bottom-right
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
    resize(740, 540);
    setMinimumSize(680, 480);

    auto *rootLay = new QHBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    // ===== Left Sidebar (fixed-height buttons -> zero overlap!) =====
    auto *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebarPanel");
    sidebar->setFixedWidth(188);
    auto *sideLay = new QVBoxLayout(sidebar);
    sideLay->setContentsMargins(12, 18, 12, 14);
    sideLay->setSpacing(14);

    // Brand header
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

    // Navigation buttons
    auto *navCol = new QVBoxLayout();
    navCol->setContentsMargins(0, 4, 0, 0);
    navCol->setSpacing(4);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    const QStringList navLabels = {
        QStringLiteral("  常规与热键"),
        QStringLiteral("  外观与动画"),
        QStringLiteral("  剪贴板规则"),
        QStringLiteral("  数据与关于")
    };

    for (int i = 0; i < navLabels.size(); ++i) {
        auto *btn = new QPushButton(navLabels.at(i), sidebar);
        btn->setObjectName("navBtn");
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(40);
        btn->setIconSize(QSize(16, 16));
        if (i == 0) btn->setChecked(true);
        m_navGroup->addButton(btn, i);
        m_navButtons.append(btn);
        navCol->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            m_pages->setCurrentIndex(i);
            updateNavIcons();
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
    m_pages->addWidget(wrapScrollPage(buildClipboardPage()));
    m_pages->addWidget(wrapScrollPage(buildDataPage()));
    rightCol->addWidget(m_pages, 1);

    auto *footer = new QHBoxLayout();
    footer->setContentsMargins(0, 4, 0, 0);
    footer->addStretch();
    auto *doneBtn = new QPushButton(QStringLiteral("保存并关闭"), this);
    doneBtn->setObjectName("primaryBtn");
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

void SettingsDialog::updateNavIcons()
{
    const ThemePalette pal = getThemePalette(m_settings->themePreset());
    const QColor activeFg = (pal.dark && pal.accent.lightness() > 165) ? QColor("#0B1220") : QColor("#FFFFFF");
    const VectorIcon icons[4] = {
        VectorIcon::Keyboard,
        VectorIcon::Sparkles,
        VectorIcon::Clipboard,
        VectorIcon::Database
    };
    for (int i = 0; i < m_navButtons.size() && i < 4; ++i) {
        const bool active = m_navButtons.at(i)->isChecked();
        m_navButtons.at(i)->setIcon(makeVectorIcon(icons[i], 16, active ? activeFg : pal.textSecondary));
    }
}

void SettingsDialog::applyDialogTheme()
{
    const ThemePalette pal = getThemePalette(m_settings->themePreset());
    setStyleSheet(buildDialogStyleSheet(pal));
    updateNavIcons();

    if (m_popupSegment) m_popupSegment->setPaletteColors(pal);
    if (m_densitySegment) m_densitySegment->setPaletteColors(pal);
    if (m_hideAfterCopySwitch) m_hideAfterCopySwitch->setPaletteColors(pal);
    if (m_autoPasteSwitch) m_autoPasteSwitch->setPaletteColors(pal);
    if (m_autostartSwitch) m_autostartSwitch->setPaletteColors(pal);
    if (m_animationsSwitch) m_animationsSwitch->setPaletteColors(pal);
    if (m_hoverPreviewSwitch) m_hoverPreviewSwitch->setPaletteColors(pal);
    if (m_captureImagesSwitch) m_captureImagesSwitch->setPaletteColors(pal);
    if (m_maxHistoryStepper) m_maxHistoryStepper->setPaletteColors(pal);
    if (m_maxImageMBStepper) m_maxImageMBStepper->setPaletteColors(pal);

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

    auto *title = new QLabel(QStringLiteral("常规与全局快捷键"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *card = new QFrame(page);
    card->setObjectName("cardFrame");
    auto *cLay = new QVBoxLayout(card);
    cLay->setContentsMargins(0, 4, 0, 4);
    cLay->setSpacing(0);

    // Hotkey row
    m_hotkeyCombo = new QComboBox(card);
    m_hotkeyCombo->setEditable(true);
    m_hotkeyCombo->setMinimumWidth(168);
    m_hotkeyCombo->addItems({"Alt+V", "Ctrl+Shift+V", "Ctrl+Alt+V", "Super+V", "Alt+`", "Ctrl+Alt+C"});
    m_hotkeyCombo->setCurrentText(m_settings->hotkey());
    const QString hkSub = QStringLiteral("当前热键后端：%1 · 会话：%2")
        .arg(m_hotkey ? m_hotkey->backendName() : QStringLiteral("未激活"),
             X11Helper::isX11() ? QStringLiteral("X11") : QStringLiteral("Wayland"));
    cLay->addWidget(makeSettingRow(QStringLiteral("全局呼出快捷键"), hkSub, m_hotkeyCombo, card));
    cLay->addWidget(makeDivider(card));

    // Popup mode segmented control
    m_popupSegment = new SegmentedControl(card);
    m_popupSegment->setOptions({
        {QStringLiteral("跟随光标"), static_cast<int>(PopupMode::Cursor)},
        {QStringLiteral("屏幕居中"), static_cast<int>(PopupMode::Center)},
        {QStringLiteral("记住位置"), static_cast<int>(PopupMode::RememberLast)}
    });
    m_popupSegment->setCurrentData(static_cast<int>(m_settings->popupMode()));
    m_popupSegment->setMinimumWidth(240);
    cLay->addWidget(makeSettingRow(QStringLiteral("窗口弹出位置"), QStringLiteral("决定快捷键呼出时主弹窗出现的位置"), m_popupSegment, card));
    cLay->addWidget(makeDivider(card));

    // Hide after copy
    m_hideAfterCopySwitch = new ToggleSwitch(card);
    m_hideAfterCopySwitch->setChecked(m_settings->hideAfterCopy());
    cLay->addWidget(makeSettingRow(QStringLiteral("复制后自动隐藏窗口"), QStringLiteral("点击历史条目完成复制后立即收起主弹窗"), m_hideAfterCopySwitch, card));
    cLay->addWidget(makeDivider(card));

    // Auto paste
    m_autoPasteSwitch = new ToggleSwitch(card);
    m_autoPasteSwitch->setChecked(m_settings->autoPaste());
    m_autoPasteSwitch->setEnabled(X11Helper::isX11());
    cLay->addWidget(makeSettingRow(
        QStringLiteral("选中后自动粘贴"),
        X11Helper::isX11()
            ? QStringLiteral("自动切回原窗口并发送 Ctrl+V（终端自动发送 Ctrl+Shift+V）")
            : QStringLiteral("当前为 Wayland 安全会话，点击条目后请手动按 Ctrl+V 粘贴"),
        m_autoPasteSwitch, card));
    cLay->addWidget(makeDivider(card));

    // Autostart
    m_autostartSwitch = new ToggleSwitch(card);
    m_autostartSwitch->setChecked(m_settings->autostart());
    cLay->addWidget(makeSettingRow(QStringLiteral("开机自动启动"), QStringLiteral("登录系统后自动在后台托盘静默运行"), m_autostartSwitch, card));

    lay->addWidget(card);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildAppearancePage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("外观、配色与动画"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    // Visual Theme Preset Cards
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
        if (m_settings->themePreset() == ti.id) {
            cardBtn->setChecked(true);
        }
        connect(cardBtn, &QAbstractButton::clicked, this, [this, id = ti.id]() {
            m_settings->setThemePreset(id);
            applyDialogTheme();
        });
        m_themeGroup->addButton(cardBtn, i);
        grid->addWidget(cardBtn, i / 3, i % 3);
    }
    tLay->addLayout(grid);
    lay->addWidget(themeCard);

    // Display options card
    auto *optCard = new QFrame(page);
    optCard->setObjectName("cardFrame");
    auto *oLay = new QVBoxLayout(optCard);
    oLay->setContentsMargins(0, 4, 0, 4);
    oLay->setSpacing(0);

    // Opacity slider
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
    oLay->addWidget(makeSettingRow(QStringLiteral("窗口不透明度"), QStringLiteral("实时调节主弹窗整体透明程度"), opWrap, optCard));
    oLay->addWidget(makeDivider(optCard));

    // Density segmented control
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
    oLay->addWidget(makeSettingRow(QStringLiteral("列表行高密度"), QStringLiteral("控制每张剪贴板卡片的预览行数与缩略图尺寸"), m_densitySegment, optCard));
    oLay->addWidget(makeDivider(optCard));

    // Animations toggle
    m_animationsSwitch = new ToggleSwitch(optCard);
    m_animationsSwitch->setChecked(m_settings->animationsEnabled());
    oLay->addWidget(makeSettingRow(QStringLiteral("界面过渡动画"), QStringLiteral("开启窗口淡入淡出、悬停预览及底部 Toast 动效"), m_animationsSwitch, optCard));
    oLay->addWidget(makeDivider(optCard));

    // Hover preview toggle
    m_hoverPreviewSwitch = new ToggleSwitch(optCard);
    m_hoverPreviewSwitch->setChecked(m_settings->hoverPreviewEnabled());
    oLay->addWidget(makeSettingRow(QStringLiteral("悬停完整预览"), QStringLiteral("鼠标在条目停留片刻自动弹出高清大图/长文预览（随时可按 Space 触发）"), m_hoverPreviewSwitch, optCard));

    lay->addWidget(optCard);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildClipboardPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("剪贴板监听与存储规则"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *card = new QFrame(page);
    card->setObjectName("cardFrame");
    auto *cLay = new QVBoxLayout(card);
    cLay->setContentsMargins(0, 4, 0, 4);
    cLay->setSpacing(0);

    m_maxHistoryStepper = new NumberStepper(50, 5000, 50, QStringLiteral("条"), card);
    m_maxHistoryStepper->setValue(m_settings->maxHistory());
    cLay->addWidget(makeSettingRow(
        QStringLiteral("历史记录上限"),
        QStringLiteral("超出上限时自动清理最旧的普通条目（置顶与收藏条目永久保留）"),
        m_maxHistoryStepper, card));
    cLay->addWidget(makeDivider(card));

    m_captureImagesSwitch = new ToggleSwitch(card);
    m_captureImagesSwitch->setChecked(m_settings->captureImages());
    cLay->addWidget(makeSettingRow(
        QStringLiteral("监听图片剪贴板"),
        QStringLiteral("自动保存复制的截图与图片，并生成本地高清缩略图"),
        m_captureImagesSwitch, card));
    cLay->addWidget(makeDivider(card));

    m_maxImageMBStepper = new NumberStepper(1, 100, 5, QStringLiteral("MB"), card);
    m_maxImageMBStepper->setValue(m_settings->maxImageSizeMB());
    cLay->addWidget(makeSettingRow(
        QStringLiteral("单张图片体积上限"),
        QStringLiteral("忽略超过该体积的超大位图，避免占用过多磁盘空间"),
        m_maxImageMBStepper, card));

    lay->addWidget(card);

    // Keyboard efficiency cheat sheet
    auto *tipsCard = new QFrame(page);
    tipsCard->setObjectName("cardFrame");
    auto *tipsLay = new QVBoxLayout(tipsCard);
    tipsLay->setContentsMargins(16, 14, 16, 14);
    tipsLay->setSpacing(8);

    auto *tipsTitle = new QLabel(QStringLiteral("快捷键效率速查"), tipsCard);
    tipsTitle->setObjectName("rowTitle");
    tipsLay->addWidget(tipsTitle);

    auto *tipsText = new QLabel(QStringLiteral(
        "•  ↑ / ↓ 切换选中项，Enter 复制，Shift+Enter 纯文本复制\n"
        "•  1~9（搜索框为空）或 Alt+1~9 快速选用前 9 条记录\n"
        "•  Space 空格键一键预览长文本、色值或高清大图\n"
        "•  Ctrl+I 或点击卡片右上角 (i) 打开详情，编辑正文、备注与彩色标签"), tipsCard);
    tipsText->setObjectName("mutedLabel");
    tipsText->setWordWrap(true);
    tipsLay->addWidget(tipsText);
    lay->addWidget(tipsCard);

    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildDataPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 6, 0);
    lay->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("数据管理、备份与关于"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    // 4-tile storage summary card
    auto *statsCard = new QFrame(page);
    statsCard->setObjectName("cardFrame");
    auto *sLay = new QVBoxLayout(statsCard);
    sLay->setContentsMargins(16, 14, 16, 14);
    sLay->setSpacing(12);

    auto *tilesRow = new QHBoxLayout();
    tilesRow->setSpacing(10);

    auto makeTile = [&](const QString &label, QLabel *&outVal) {
        auto *tile = new QFrame(statsCard);
        tile->setStyleSheet("QFrame { background: rgba(128,128,128,0.08); border-radius: 9px; border: none; }");
        auto *tl = new QVBoxLayout(tile);
        tl->setContentsMargins(10, 8, 10, 8);
        tl->setSpacing(2);
        outVal = new QLabel("0", tile);
        outVal->setStyleSheet("font-size: 18px; font-weight: 700;");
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
    m_openDirBtn->setIconSize(QSize(14, 14));
    m_openDirBtn->setCursor(Qt::PointingHandCursor);
    connect(m_openDirBtn, &QPushButton::clicked, this, &SettingsDialog::onOpenDataDir);

    m_exportBtn = new QPushButton(QStringLiteral(" 导出 JSON 备份"), statsCard);
    m_exportBtn->setIconSize(QSize(14, 14));
    m_exportBtn->setCursor(Qt::PointingHandCursor);
    connect(m_exportBtn, &QPushButton::clicked, this, &SettingsDialog::onExportBackup);

    m_importBtn = new QPushButton(QStringLiteral(" 导入 JSON 恢复"), statsCard);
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
    clearNormBtn->setCursor(Qt::PointingHandCursor);
    connect(clearNormBtn, &QPushButton::clicked, this, &SettingsDialog::onClearNormal);
    auto *clearAllBtn = new QPushButton(QStringLiteral("彻底清空全部数据"), statsCard);
    clearAllBtn->setObjectName("dangerBtn");
    clearAllBtn->setCursor(Qt::PointingHandCursor);
    connect(clearAllBtn, &QPushButton::clicked, this, &SettingsDialog::onClearAll);
    dangerRow->addWidget(clearNormBtn);
    dangerRow->addWidget(clearAllBtn);
    dangerRow->addStretch();
    sLay->addLayout(dangerRow);

    lay->addWidget(statsCard);

    // About card
    auto *aboutCard = new QFrame(page);
    aboutCard->setObjectName("cardFrame");
    auto *aRow = new QHBoxLayout(aboutCard);
    aRow->setContentsMargins(16, 14, 16, 14);
    aRow->setSpacing(14);

    auto *aboutIcon = new QLabel(aboutCard);
    aboutIcon->setPixmap(createAppPixmap(42, 2.0));
    aboutIcon->setFixedSize(42, 42);
    aRow->addWidget(aboutIcon, 0, Qt::AlignTop);

    auto *aboutLbl = new QLabel(QStringLiteral(
        "<b>QClip v%1</b> — 原生轻量级 Linux / 统信 UOS 20 剪贴板管理器<br>"
        "C++17 · Qt 5 · SQLite WAL · Wayland wlr-data-control · DDE Keybinding<br>"
        "开源仓库：https://github.com/lilers3269/qclip").arg(QCLIP_VERSION), aboutCard);
    aboutLbl->setObjectName("mutedLabel");
    aboutLbl->setTextFormat(Qt::RichText);
    aboutLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
    aboutLbl->setWordWrap(true);
    aRow->addWidget(aboutLbl, 1);
    lay->addWidget(aboutCard);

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
    if (m_db) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_db->dataDir()));
    }
}

void SettingsDialog::onApplyAndClose()
{
    m_settings->setHotkey(m_hotkeyCombo->currentText().trimmed());
    m_settings->setPopupMode(static_cast<PopupMode>(m_popupSegment->currentData()));
    m_settings->setHideAfterCopy(m_hideAfterCopySwitch->isChecked());
    m_settings->setAutoPaste(m_autoPasteSwitch->isChecked());
    m_settings->setAutostart(m_autostartSwitch->isChecked());

    m_settings->setWindowOpacity(m_opacitySlider->value());
    m_settings->setRowDensity(static_cast<RowDensity>(m_densitySegment->currentData()));
    m_settings->setAnimationsEnabled(m_animationsSwitch->isChecked());
    m_settings->setHoverPreviewEnabled(m_hoverPreviewSwitch->isChecked());

    m_settings->setMaxHistory(m_maxHistoryStepper->value());
    m_settings->setCaptureImages(m_captureImagesSwitch->isChecked());
    m_settings->setMaxImageSizeMB(m_maxImageMBStepper->value());
    accept();
}

} // namespace qclip
