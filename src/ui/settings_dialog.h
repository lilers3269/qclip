#pragma once

#include <QDialog>
#include <QList>

class QButtonGroup;
class QComboBox;
class QLabel;
class QLineEdit;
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
    void onChooseBgImage();
    void onClearBgImage();
    void onTestSound();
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
    QWidget *buildInteractionPage();
    QWidget *buildPrivacyPage();
    QWidget *buildDataPage();
    QWidget *buildAboutPage();
    QWidget *makeSettingRow(const QString &title, const QString &subtitle, QWidget *control, QWidget *parent);
    QWidget *makeDivider(QWidget *parent);
    QComboBox *makeMouseActionCombo(QWidget *parent, bool includeSelectOnly);
    void applyDialogTheme();
    void updateNavIcons();
    static QString formatSize(qint64 bytes);

    Settings *m_settings;
    Database *m_db;
    GlobalHotkey *m_hotkey;

    QButtonGroup *m_navGroup = nullptr;
    QList<QPushButton *> m_navButtons;
    QStackedWidget *m_pages = nullptr;

    // 1. General & Edge Dock
    QComboBox *m_hotkeyCombo = nullptr;
    SegmentedControl *m_popupSegment = nullptr;
    ToggleSwitch *m_edgeDockSwitch = nullptr;
    SegmentedControl *m_edgeSideSegment = nullptr;
    NumberStepper *m_edgeHideDelayStepper = nullptr;
    ToggleSwitch *m_autostartSwitch = nullptr;

    // 2. Appearance & Background
    QButtonGroup *m_themeGroup = nullptr;
    QLabel *m_bgPathLabel = nullptr;
    QPushButton *m_pickBgBtn = nullptr;
    QPushButton *m_clearBgBtn = nullptr;
    QSlider *m_bgOpacitySlider = nullptr;
    QLabel *m_bgOpacityValLabel = nullptr;
    QSlider *m_opacitySlider = nullptr;
    QLabel *m_opacityValLabel = nullptr;
    NumberStepper *m_radiusStepper = nullptr;
    NumberStepper *m_fontSizeStepper = nullptr;
    SegmentedControl *m_densitySegment = nullptr;
    ToggleSwitch *m_animationsSwitch = nullptr;
    ToggleSwitch *m_hoverPreviewSwitch = nullptr;

    // 3. Interaction & Sound
    QComboBox *m_leftClickCombo = nullptr;
    QComboBox *m_doubleClickCombo = nullptr;
    QComboBox *m_middleClickCombo = nullptr;
    ToggleSwitch *m_hideAfterCopySwitch = nullptr;
    ToggleSwitch *m_moveToTopSwitch = nullptr;
    ToggleSwitch *m_clearSearchSwitch = nullptr;
    ToggleSwitch *m_autoPasteSwitch = nullptr;
    ToggleSwitch *m_soundSwitch = nullptr;
    QPushButton *m_testSoundBtn = nullptr;
    ToggleSwitch *m_toastSwitch = nullptr;

    // 4. Clipboard & Privacy
    NumberStepper *m_maxHistoryStepper = nullptr;
    ToggleSwitch *m_captureTextSwitch = nullptr;
    ToggleSwitch *m_captureHtmlSwitch = nullptr;
    ToggleSwitch *m_captureImagesSwitch = nullptr;
    ToggleSwitch *m_captureFilesSwitch = nullptr;
    NumberStepper *m_maxImageMBStepper = nullptr;
    QLineEdit *m_appBlacklistEdit = nullptr;
    QLineEdit *m_keywordBlacklistEdit = nullptr;

    // 5. Data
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
