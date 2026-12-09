#include "ui/settings_dialog.h"
#include "core/settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

namespace qclip {

SettingsDialog::SettingsDialog(Settings *settings, QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
{
    setWindowTitle(QStringLiteral("QClip 设置"));
    setMinimumWidth(360);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 16);
    layout->setSpacing(14);

    auto *form = new QFormLayout();
    form->setSpacing(10);

    m_hotkeyCombo = new QComboBox(this);
    m_hotkeyCombo->setEditable(true);
    m_hotkeyCombo->addItems({
        "Alt+V",
        "Ctrl+Shift+V",
        "Ctrl+Alt+V",
        "Super+V",
        "Alt+`",
        "Ctrl+Alt+C"
    });
    m_hotkeyCombo->setCurrentText(m_settings->hotkey());
    form->addRow(QStringLiteral("全局呼出快捷键："), m_hotkeyCombo);

    m_popupModeCombo = new QComboBox(this);
    m_popupModeCombo->addItem(QStringLiteral("跟随鼠标光标"), static_cast<int>(PopupMode::Cursor));
    m_popupModeCombo->addItem(QStringLiteral("屏幕居中显示"), static_cast<int>(PopupMode::Center));
    m_popupModeCombo->addItem(QStringLiteral("记住上次位置"), static_cast<int>(PopupMode::RememberLast));
    const int modeIdx = m_popupModeCombo->findData(static_cast<int>(m_settings->popupMode()));
    if (modeIdx >= 0) m_popupModeCombo->setCurrentIndex(modeIdx);
    form->addRow(QStringLiteral("窗口弹出位置："), m_popupModeCombo);

    m_maxHistorySpin = new QSpinBox(this);
    m_maxHistorySpin->setRange(50, 5000);
    m_maxHistorySpin->setSingleStep(50);
    m_maxHistorySpin->setSuffix(QStringLiteral(" 条"));
    m_maxHistorySpin->setValue(m_settings->maxHistory());
    form->addRow(QStringLiteral("最大历史条数："), m_maxHistorySpin);

    m_autoPasteCheck = new QCheckBox(QStringLiteral("选中条目后自动粘贴到原窗口（终端自动发 Ctrl+Shift+V）"), this);
    m_autoPasteCheck->setChecked(m_settings->autoPaste());
    form->addRow(QString(), m_autoPasteCheck);

    m_darkThemeCheck = new QCheckBox(QStringLiteral("启用深色主题"), this);
    m_darkThemeCheck->setChecked(m_settings->darkTheme());
    form->addRow(QString(), m_darkThemeCheck);

    m_autostartCheck = new QCheckBox(QStringLiteral("开机自动启动（后台托盘运行）"), this);
    m_autostartCheck->setChecked(m_settings->autostart());
    form->addRow(QString(), m_autostartCheck);

    layout->addLayout(form);

    auto *tip = new QLabel(QStringLiteral("提示：收藏和置顶的条目不会被历史上限自动清理。"), this);
    tip->setStyleSheet("color: gray; font-size: 11px;");
    layout->addWidget(tip);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void SettingsDialog::onAccept()
{
    m_settings->setHotkey(m_hotkeyCombo->currentText().trimmed());
    m_settings->setPopupMode(static_cast<PopupMode>(m_popupModeCombo->currentData().toInt()));
    m_settings->setMaxHistory(m_maxHistorySpin->value());
    m_settings->setAutoPaste(m_autoPasteCheck->isChecked());
    m_settings->setDarkTheme(m_darkThemeCheck->isChecked());
    m_settings->setAutostart(m_autostartCheck->isChecked());
    accept();
}

} // namespace qclip
