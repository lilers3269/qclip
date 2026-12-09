#include "ui/settings_dialog.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/global_hotkey.h"
#include "platform/x11_helper.h"
#include "ui/theme.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace qclip {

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
    resize(660, 480);

    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    auto *bodyRow = new QHBoxLayout();
    bodyRow->setContentsMargins(0, 0, 0, 0);
    bodyRow->setSpacing(0);

    // Left navigation sidebar
    auto *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebarPanel");
    sidebar->setFixedWidth(156);
    auto *sideLay = new QVBoxLayout(sidebar);
    sideLay->setContentsMargins(6, 14, 6, 12);
    sideLay->setSpacing(8);

    auto *brand = new QLabel(QStringLiteral("  QClip 设置"), sidebar);
    brand->setObjectName("sectionTitle");
    sideLay->addWidget(brand);

    m_navList = new QListWidget(sidebar);
    m_navList->setObjectName("navList");
    m_navList->addItem(QStringLiteral("常规与热键"));
    m_navList->addItem(QStringLiteral("外观与动画"));
    m_navList->addItem(QStringLiteral("剪贴板规则"));
    m_navList->addItem(QStringLiteral("数据与关于"));
    m_navList->setCurrentRow(0);
    sideLay->addWidget(m_navList, 1);

    auto *verLbl = new QLabel(QString("  v%1").arg(QCLIP_VERSION), sidebar);
    verLbl->setObjectName("mutedLabel");
    sideLay->addWidget(verLbl);

    bodyRow->addWidget(sidebar);

    // Right stacked pages + bottom save bar
    auto *rightCol = new QVBoxLayout();
    rightCol->setContentsMargins(18, 16, 18, 14);
    rightCol->setSpacing(12);

    m_pages = new QStackedWidget(this);
    m_pages->addWidget(buildGeneralPage());
    m_pages->addWidget(buildAppearancePage());
    m_pages->addWidget(buildClipboardPage());
    m_pages->addWidget(buildDataPage());
    rightCol->addWidget(m_pages, 1);

    connect(m_navList, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);

    auto *footer = new QHBoxLayout();
    footer->addStretch();
    auto *doneBtn = new QPushButton(QStringLiteral("保存并关闭"), this);
    doneBtn->setObjectName("primaryBtn");
    connect(doneBtn, &QPushButton::clicked, this, &SettingsDialog::onApplyAndClose);
    footer->addWidget(doneBtn);
    rightCol->addLayout(footer);

    bodyRow->addLayout(rightCol, 1);
    rootLay->addLayout(bodyRow, 1);

    applyDialogTheme();
    refreshStats();
}

void SettingsDialog::applyDialogTheme()
{
    setStyleSheet(buildDialogStyleSheet(getThemePalette(m_settings->themePreset())));
}

QWidget *SettingsDialog::buildGeneralPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("常规与全局快捷键"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *card = new QFrame(page);
    card->setObjectName("cardFrame");
    auto *form = new QFormLayout(card);
    form->setSpacing(11);

    m_hotkeyCombo = new QComboBox(card);
    m_hotkeyCombo->setEditable(true);
    m_hotkeyCombo->addItems({"Alt+V", "Ctrl+Shift+V", "Ctrl+Alt+V", "Super+V", "Alt+`", "Ctrl+Alt+C"});
    m_hotkeyCombo->setCurrentText(m_settings->hotkey());
    form->addRow(QStringLiteral("全局呼出快捷键："), m_hotkeyCombo);

    auto *backendHint = new QLabel(
        QStringLiteral("当前热键后端：%1 · 会话类型：%2")
            .arg(m_hotkey ? m_hotkey->backendName() : QStringLiteral("未知"),
                 X11Helper::isX11() ? QStringLiteral("X11") : QStringLiteral("Wayland")),
        card);
    backendHint->setObjectName("mutedLabel");
    form->addRow(QString(), backendHint);

    m_popupModeCombo = new QComboBox(card);
    m_popupModeCombo->addItem(QStringLiteral("跟随鼠标光标"), static_cast<int>(PopupMode::Cursor));
    m_popupModeCombo->addItem(QStringLiteral("屏幕居中显示"), static_cast<int>(PopupMode::Center));
    m_popupModeCombo->addItem(QStringLiteral("记住上次位置"), static_cast<int>(PopupMode::RememberLast));
    const int modeIdx = m_popupModeCombo->findData(static_cast<int>(m_settings->popupMode()));
    if (modeIdx >= 0) m_popupModeCombo->setCurrentIndex(modeIdx);
    form->addRow(QStringLiteral("窗口弹出位置："), m_popupModeCombo);

    m_hideAfterCopyCheck = new QCheckBox(QStringLiteral("点击历史条目复制后自动隐藏窗口"), card);
    m_hideAfterCopyCheck->setChecked(m_settings->hideAfterCopy());
    form->addRow(QString(), m_hideAfterCopyCheck);

    m_autoPasteCheck = new QCheckBox(
        X11Helper::isX11()
            ? QStringLiteral("选中条目后自动粘贴到原窗口（终端自动发 Ctrl+Shift+V）")
            : QStringLiteral("选中条目后自动粘贴（仅 X11 支持；Wayland 下请按 Ctrl+V）"),
        card);
    m_autoPasteCheck->setChecked(m_settings->autoPaste());
    m_autoPasteCheck->setEnabled(X11Helper::isX11());
    form->addRow(QString(), m_autoPasteCheck);

    m_autostartCheck = new QCheckBox(QStringLiteral("开机自动启动（后台托盘常驻）"), card);
    m_autostartCheck->setChecked(m_settings->autostart());
    form->addRow(QString(), m_autostartCheck);

    lay->addWidget(card);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildAppearancePage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("外观、配色与动画"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    // Theme preset selector (live preview)
    auto *themeCard = new QFrame(page);
    themeCard->setObjectName("cardFrame");
    auto *tLay = new QVBoxLayout(themeCard);
    tLay->setSpacing(8);

    auto *tLbl = new QLabel(QStringLiteral("主题配色（点击即时预览）："), themeCard);
    tLay->addWidget(tLbl);

    auto *grid = new QGridLayout();
    grid->setSpacing(8);
    m_themeGroup = new QButtonGroup(this);
    m_themeGroup->setExclusive(true);

    const QList<ThemeInfo> themes = availableThemes();
    for (int i = 0; i < themes.size(); ++i) {
        const ThemeInfo &ti = themes.at(i);
        auto *btn = new QPushButton(QStringLiteral("●  %1").arg(ti.name), themeCard);
        btn->setObjectName("themeCard");
        btn->setCheckable(true);
        btn->setProperty("presetId", ti.id);
        btn->setStyleSheet(QString(
            "QPushButton#themeCard { background:%1; color:%2; border:1.5px solid %3; border-radius:9px; padding:8px 10px; font-weight:600; }"
            "QPushButton#themeCard:checked { border:2.5px solid %4; }")
            .arg(ti.previewCard.name(),
                 ti.dark ? "#F1F5F9" : "#182030",
                 ti.dark ? "#334155" : "#CBD5E1",
                 ti.previewAccent.name()));
        if (m_settings->themePreset() == ti.id) {
            btn->setChecked(true);
        }
        connect(btn, &QPushButton::clicked, this, [this, id = ti.id]() {
            m_settings->setThemePreset(id);
            applyDialogTheme();
        });
        m_themeGroup->addButton(btn, i);
        grid->addWidget(btn, i / 3, i % 3);
    }
    tLay->addLayout(grid);
    lay->addWidget(themeCard);

    // Opacity, density, animations
    auto *optCard = new QFrame(page);
    optCard->setObjectName("cardFrame");
    auto *form = new QFormLayout(optCard);
    form->setSpacing(10);

    auto *opRow = new QHBoxLayout();
    m_opacitySlider = new QSlider(Qt::Horizontal, optCard);
    m_opacitySlider->setRange(65, 100);
    m_opacitySlider->setValue(m_settings->windowOpacity());
    m_opacityValLabel = new QLabel(QString("%1%").arg(m_settings->windowOpacity()), optCard);
    m_opacityValLabel->setFixedWidth(40);
    connect(m_opacitySlider, &QSlider::valueChanged, this, [this](int val) {
        m_opacityValLabel->setText(QString("%1%").arg(val));
        m_settings->setWindowOpacity(val);
    });
    opRow->addWidget(m_opacitySlider, 1);
    opRow->addWidget(m_opacityValLabel);
    form->addRow(QStringLiteral("窗口不透明度："), opRow);

    m_densityCombo = new QComboBox(optCard);
    m_densityCombo->addItem(QStringLiteral("紧凑（单屏显示更多条目）"), static_cast<int>(RowDensity::Compact));
    m_densityCombo->addItem(QStringLiteral("舒适（推荐，均衡预览与备注）"), static_cast<int>(RowDensity::Comfortable));
    m_densityCombo->addItem(QStringLiteral("宽松（展示更多正文与更大缩略图）"), static_cast<int>(RowDensity::Spacious));
    const int dIdx = m_densityCombo->findData(static_cast<int>(m_settings->rowDensity()));
    if (dIdx >= 0) m_densityCombo->setCurrentIndex(dIdx);
    connect(m_densityCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (idx >= 0) {
            m_settings->setRowDensity(static_cast<RowDensity>(m_densityCombo->itemData(idx).toInt()));
        }
    });
    form->addRow(QStringLiteral("列表行高密度："), m_densityCombo);

    m_animationsCheck = new QCheckBox(QStringLiteral("启用窗口淡入淡出与 Toast 过渡动画"), optCard);
    m_animationsCheck->setChecked(m_settings->animationsEnabled());
    form->addRow(QString(), m_animationsCheck);

    m_hoverPreviewCheck = new QCheckBox(QStringLiteral("鼠标悬停条目时自动弹出完整内容预览浮窗（也可按 Space 触发）"), optCard);
    m_hoverPreviewCheck->setChecked(m_settings->hoverPreviewEnabled());
    form->addRow(QString(), m_hoverPreviewCheck);

    lay->addWidget(optCard);
    lay->addStretch();
    return page;
}

QWidget *SettingsDialog::buildClipboardPage()
{
    auto *page = new QWidget(this);
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("剪贴板监听与存储规则"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *card = new QFrame(page);
    card->setObjectName("cardFrame");
    auto *form = new QFormLayout(card);
    form->setSpacing(11);

    m_maxHistorySpin = new QSpinBox(card);
    m_maxHistorySpin->setRange(50, 5000);
    m_maxHistorySpin->setSingleStep(50);
    m_maxHistorySpin->setSuffix(QStringLiteral(" 条"));
    m_maxHistorySpin->setValue(m_settings->maxHistory());
    form->addRow(QStringLiteral("历史记录上限："), m_maxHistorySpin);

    m_captureImagesCheck = new QCheckBox(QStringLiteral("记录剪贴板中的图片内容（自动生成本地缩略图）"), card);
    m_captureImagesCheck->setChecked(m_settings->captureImages());
    form->addRow(QString(), m_captureImagesCheck);

    m_maxImageMBSpin = new QSpinBox(card);
    m_maxImageMBSpin->setRange(1, 100);
    m_maxImageMBSpin->setSuffix(" MB");
    m_maxImageMBSpin->setValue(m_settings->maxImageSizeMB());
    form->addRow(QStringLiteral("单张图片体积上限："), m_maxImageMBSpin);

    lay->addWidget(card);

    auto *tipsCard = new QFrame(page);
    tipsCard->setObjectName("cardFrame");
    auto *tipsLay = new QVBoxLayout(tipsCard);
    auto *tipsTitle = new QLabel(QStringLiteral("键盘效率速查"), tipsCard);
    tipsTitle->setStyleSheet("font-weight: 700;");
    tipsLay->addWidget(tipsTitle);

    auto *tipsText = new QLabel(QStringLiteral(
        "•  ↑ / ↓ 键切换条目，Enter 复制，Shift+Enter 纯文本复制\n"
        "•  1~9（搜索框为空）或 Alt+1~9 快速选中前 9 条记录\n"
        "•  Space 空格键快速预览当前选中条目的完整内容 / 高清大图\n"
        "•  Ctrl+I 或点击卡片右上角 (i) 打开详情，支持编辑正文、备注与彩色标签\n"
        "•  置顶与收藏的条目不会受到历史记录上限自动清理的影响"), tipsCard);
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
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("数据管理、备份与关于"), page);
    title->setObjectName("sectionTitle");
    lay->addWidget(title);

    auto *statsCard = new QFrame(page);
    statsCard->setObjectName("cardFrame");
    auto *sLay = new QVBoxLayout(statsCard);
    sLay->setSpacing(8);

    m_statsLabel = new QLabel(statsCard);
    m_statsLabel->setWordWrap(true);
    sLay->addWidget(m_statsLabel);

    auto *dirRow = new QHBoxLayout();
    auto *openDirBtn = new QPushButton(QStringLiteral("打开数据目录"), statsCard);
    connect(openDirBtn, &QPushButton::clicked, this, &SettingsDialog::onOpenDataDir);
    auto *exportBtn = new QPushButton(QStringLiteral("导出 JSON 备份..."), statsCard);
    connect(exportBtn, &QPushButton::clicked, this, &SettingsDialog::onExportBackup);
    auto *importBtn = new QPushButton(QStringLiteral("导入 JSON 恢复..."), statsCard);
    connect(importBtn, &QPushButton::clicked, this, &SettingsDialog::onImportBackup);
    dirRow->addWidget(openDirBtn);
    dirRow->addWidget(exportBtn);
    dirRow->addWidget(importBtn);
    dirRow->addStretch();
    sLay->addLayout(dirRow);

    auto *dangerRow = new QHBoxLayout();
    auto *clearNormBtn = new QPushButton(QStringLiteral("清空非收藏历史"), statsCard);
    connect(clearNormBtn, &QPushButton::clicked, this, &SettingsDialog::onClearNormal);
    auto *clearAllBtn = new QPushButton(QStringLiteral("彻底清空全部数据"), statsCard);
    clearAllBtn->setObjectName("dangerBtn");
    connect(clearAllBtn, &QPushButton::clicked, this, &SettingsDialog::onClearAll);
    dangerRow->addWidget(clearNormBtn);
    dangerRow->addWidget(clearAllBtn);
    dangerRow->addStretch();
    sLay->addLayout(dangerRow);

    lay->addWidget(statsCard);

    auto *aboutCard = new QFrame(page);
    aboutCard->setObjectName("cardFrame");
    auto *aLay = new QVBoxLayout(aboutCard);
    auto *aboutLbl = new QLabel(QStringLiteral(
        "QClip v%1 — 专为 Linux / 统信 UOS 20（ARM64 / glibc 2.28）打造的轻量原生剪贴板工具\n"
        "技术栈：C++17 · Qt 5 · SQLite WAL · Wayland wlr-data-control · DDE Keybinding D-Bus\n"
        "项目地址：https://github.com/lilers3269/qclip").arg(QCLIP_VERSION), aboutCard);
    aboutLbl->setObjectName("mutedLabel");
    aboutLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
    aboutLbl->setWordWrap(true);
    aLay->addWidget(aboutLbl);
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
    if (!m_db || !m_statsLabel) return;
    const StorageStats st = m_db->storageStats();
    m_statsLabel->setText(QStringLiteral(
        "历史总条目：%1 条（其中收藏 %2 条 · 置顶 %3 条 · 图片 %4 张）\n"
        "数据库占用：%5  ·  图片缓存占用：%6\n"
        "存储位置：%7")
        .arg(st.totalItems)
        .arg(st.favoriteItems)
        .arg(st.pinnedItems)
        .arg(st.imageItems)
        .arg(formatSize(st.dbBytes))
        .arg(formatSize(st.mediaBytes))
        .arg(m_db->dataDir()));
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
    m_settings->setPopupMode(static_cast<PopupMode>(m_popupModeCombo->currentData().toInt()));
    m_settings->setHideAfterCopy(m_hideAfterCopyCheck->isChecked());
    m_settings->setAutoPaste(m_autoPasteCheck->isChecked());
    m_settings->setAutostart(m_autostartCheck->isChecked());

    m_settings->setWindowOpacity(m_opacitySlider->value());
    m_settings->setRowDensity(static_cast<RowDensity>(m_densityCombo->currentData().toInt()));
    m_settings->setAnimationsEnabled(m_animationsCheck->isChecked());
    m_settings->setHoverPreviewEnabled(m_hoverPreviewCheck->isChecked());

    m_settings->setMaxHistory(m_maxHistorySpin->value());
    m_settings->setCaptureImages(m_captureImagesCheck->isChecked());
    m_settings->setMaxImageSizeMB(m_maxImageMBSpin->value());
    accept();
}

} // namespace qclip
