#pragma once

#include <QDialog>
#include <QList>

class QButtonGroup;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QStackedWidget;

namespace qclip {

class Database;
class GlobalHotkey;
class NumberStepper;
class SegmentedControl;
class Settings;
class ToggleSwitch;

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
    QWidget *wrapScrollPage(QWidget *content);
    QWidget *buildGeneralPage();
    QWidget *buildAppearancePage();
    QWidget *buildClipboardPage();
    QWidget *buildDataPage();
    QWidget *makeSettingRow(const QString &title, const QString &subtitle, QWidget *control, QWidget *parent);
    QWidget *makeDivider(QWidget *parent);
    void applyDialogTheme();
    void updateNavIcons();
    static QString formatSize(qint64 bytes);

    Settings *m_settings;
    Database *m_db;
    GlobalHotkey *m_hotkey;

    QButtonGroup *m_navGroup = nullptr;
    QList<QPushButton *> m_navButtons;
    QStackedWidget *m_pages = nullptr;

    // General
    QComboBox *m_hotkeyCombo = nullptr;
    SegmentedControl *m_popupSegment = nullptr;
    ToggleSwitch *m_hideAfterCopySwitch = nullptr;
    ToggleSwitch *m_autoPasteSwitch = nullptr;
    ToggleSwitch *m_autostartSwitch = nullptr;

    // Appearance
    QButtonGroup *m_themeGroup = nullptr;
    QSlider *m_opacitySlider = nullptr;
    QLabel *m_opacityValLabel = nullptr;
    SegmentedControl *m_densitySegment = nullptr;
    ToggleSwitch *m_animationsSwitch = nullptr;
    ToggleSwitch *m_hoverPreviewSwitch = nullptr;

    // Clipboard
    NumberStepper *m_maxHistoryStepper = nullptr;
    ToggleSwitch *m_captureImagesSwitch = nullptr;
    NumberStepper *m_maxImageMBStepper = nullptr;

    // Data
    QLabel *m_statTotalVal = nullptr;
    QLabel *m_statFavVal = nullptr;
    QLabel *m_statPinVal = nullptr;
    QLabel *m_statImgVal = nullptr;
    QLabel *m_storageDetailLbl = nullptr;
    QPushButton *m_openDirBtn = nullptr;
    QPushButton *m_exportBtn = nullptr;
    QPushButton *m_importBtn = nullptr;
};

} // namespace qclip
