#pragma once

#include <QDialog>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QSlider;
class QSpinBox;
class QStackedWidget;

namespace qclip {

class Database;
class GlobalHotkey;
class Settings;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    SettingsDialog(Settings *settings,
                   Database *db,
                   GlobalHotkey *hotkey,
                   QWidget *parent = nullptr);

private slots:
    void onApplyAndClose();
    void onExportBackup();
    void onImportBackup();
    void onClearNormal();
    void onClearAll();
    void onOpenDataDir();
    void refreshStats();

private:
    QWidget *buildGeneralPage();
    QWidget *buildAppearancePage();
    QWidget *buildClipboardPage();
    QWidget *buildDataPage();
    void applyDialogTheme();
    static QString formatSize(qint64 bytes);

    Settings *m_settings;
    Database *m_db;
    GlobalHotkey *m_hotkey;

    QListWidget *m_navList = nullptr;
    QStackedWidget *m_pages = nullptr;

    // General
    QComboBox *m_hotkeyCombo = nullptr;
    QComboBox *m_popupModeCombo = nullptr;
    QCheckBox *m_hideAfterCopyCheck = nullptr;
    QCheckBox *m_autoPasteCheck = nullptr;
    QCheckBox *m_autostartCheck = nullptr;

    // Appearance
    QButtonGroup *m_themeGroup = nullptr;
    QSlider *m_opacitySlider = nullptr;
    QLabel *m_opacityValLabel = nullptr;
    QComboBox *m_densityCombo = nullptr;
    QCheckBox *m_animationsCheck = nullptr;
    QCheckBox *m_hoverPreviewCheck = nullptr;

    // Clipboard
    QSpinBox *m_maxHistorySpin = nullptr;
    QCheckBox *m_captureImagesCheck = nullptr;
    QSpinBox *m_maxImageMBSpin = nullptr;

    // Data
    QLabel *m_statsLabel = nullptr;
};

} // namespace qclip
