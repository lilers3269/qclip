#pragma once

#include <QDialog>

class QCheckBox;
class QComboBox;
class QSpinBox;

namespace qclip {

class Settings;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(Settings *settings, QWidget *parent = nullptr);

private slots:
    void onAccept();

private:
    Settings *m_settings;
    QComboBox *m_hotkeyCombo;
    QComboBox *m_popupModeCombo;
    QSpinBox *m_maxHistorySpin;
    QCheckBox *m_autoPasteCheck;
    QCheckBox *m_darkThemeCheck;
    QCheckBox *m_autostartCheck;
};

} // namespace qclip
