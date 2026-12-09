#include "ui/theme.h"

#include <QHash>

namespace qclip {

QList<ThemeInfo> availableThemes()
{
    return {
        {"dusk_blue", QStringLiteral("暮蓝深境"), true,  QColor("#111827"), QColor("#1C2538"), QColor("#38BDF8")},
        {"midnight",  QStringLiteral("深邃暗夜"), true,  QColor("#14161D"), QColor("#1E222E"), QColor("#6366F1")},
        {"emerald",   QStringLiteral("森影暗绿"), true,  QColor("#0F1A17"), QColor("#172824"), QColor("#10B981")},
        {"daylight",  QStringLiteral("纯净浅色"), false, QColor("#F4F6FB"), QColor("#FFFFFF"), QColor("#2563EB")},
        {"sakura",    QStringLiteral("樱绯浅雾"), false, QColor("#FDF4F7"), QColor("#FFFFFF"), QColor("#EC4899")}
    };
}

ThemePalette getThemePalette(bool dark)
{
    return getThemePalette(dark ? QStringLiteral("dusk_blue") : QStringLiteral("daylight"));
}

ThemePalette getThemePalette(const QString &presetId)
{
    ThemePalette p;
    p.presetId = presetId;

    if (presetId == QLatin1String("midnight")) {
        p.dark = true;
        p.windowBg = QColor("#14161D");
        p.windowBorder = QColor("#2A2E3D");
        p.surfaceBg = QColor("#1A1D27");
        p.cardBg = QColor("#1E222E");
        p.cardHoverBg = QColor("#252B3B");
        p.cardSelectedBg = QColor("#272F4A");
        p.cardBorder = QColor("#2A3042");
        p.cardSelectedBorder = QColor("#6366F1");
        p.textPrimary = QColor("#F1F5F9");
        p.textSecondary = QColor("#A6B0C3");
        p.textMuted = QColor("#6E788E");
        p.accent = QColor("#6366F1");
        p.accentHover = QColor("#818CF8");
        p.accentSoft = QColor(99, 102, 241, 38);
        p.pinColor = QColor("#38BDF8");
        p.favColor = QColor("#F59E0B");
        p.noteColor = QColor("#A78BFA");
        p.dangerColor = QColor("#F87171");
        p.badgeBg = QColor("#2A3142");
        p.badgeText = QColor("#C2CCE0");
        p.linkColor = QColor("#818CF8");
        p.actionHoverBg = QColor(255, 255, 255, 22);
    } else if (presetId == QLatin1String("emerald")) {
        p.dark = true;
        p.windowBg = QColor("#0E1916");
        p.windowBorder = QColor("#213832");
        p.surfaceBg = QColor("#13221E");
        p.cardBg = QColor("#162823");
        p.cardHoverBg = QColor("#1C342D");
        p.cardSelectedBg = QColor("#1B3B33");
        p.cardBorder = QColor("#234038");
        p.cardSelectedBorder = QColor("#10B981");
        p.textPrimary = QColor("#ECFDF5");
        p.textSecondary = QColor("#9AC2B5");
        p.textMuted = QColor("#62887C");
        p.accent = QColor("#10B981");
        p.accentHover = QColor("#34D399");
        p.accentSoft = QColor(16, 185, 129, 36);
        p.pinColor = QColor("#34D399");
        p.favColor = QColor("#FBBF24");
        p.noteColor = QColor("#6EE7B7");
        p.dangerColor = QColor("#F87171");
        p.badgeBg = QColor("#1F3831");
        p.badgeText = QColor("#B7E4D5");
        p.linkColor = QColor("#34D399");
        p.actionHoverBg = QColor(255, 255, 255, 20);
    } else if (presetId == QLatin1String("daylight")) {
        p.dark = false;
        p.windowBg = QColor("#F3F6FB");
        p.windowBorder = QColor("#D2DCEB");
        p.surfaceBg = QColor("#E9EFF8");
        p.cardBg = QColor("#FFFFFF");
        p.cardHoverBg = QColor("#F4F8FF");
        p.cardSelectedBg = QColor("#E7F0FF");
        p.cardBorder = QColor("#E1E7F2");
        p.cardSelectedBorder = QColor("#2563EB");
        p.textPrimary = QColor("#182030");
        p.textSecondary = QColor("#4A5568");
        p.textMuted = QColor("#8491A6");
        p.accent = QColor("#2563EB");
        p.accentHover = QColor("#1D4ED8");
        p.accentSoft = QColor(37, 99, 235, 26);
        p.pinColor = QColor("#0284C7");
        p.favColor = QColor("#D97706");
        p.noteColor = QColor("#7C3AED");
        p.dangerColor = QColor("#DC2626");
        p.badgeBg = QColor("#E8EEF8");
        p.badgeText = QColor("#475569");
        p.linkColor = QColor("#2563EB");
        p.actionHoverBg = QColor(15, 23, 42, 16);
    } else if (presetId == QLatin1String("sakura")) {
        p.dark = false;
        p.windowBg = QColor("#FDF4F7");
        p.windowBorder = QColor("#F1D1DE");
        p.surfaceBg = QColor("#F9E7EE");
        p.cardBg = QColor("#FFFFFF");
        p.cardHoverBg = QColor("#FFF5F9");
        p.cardSelectedBg = QColor("#FCE7F1");
        p.cardBorder = QColor("#F3DCE6");
        p.cardSelectedBorder = QColor("#EC4899");
        p.textPrimary = QColor("#2C1924");
        p.textSecondary = QColor("#6E4B5E");
        p.textMuted = QColor("#A27F92");
        p.accent = QColor("#EC4899");
        p.accentHover = QColor("#DB2777");
        p.accentSoft = QColor(236, 72, 153, 28);
        p.pinColor = QColor("#8B5CF6");
        p.favColor = QColor("#D97706");
        p.noteColor = QColor("#DB2777");
        p.dangerColor = QColor("#E11D48");
        p.badgeBg = QColor("#F7E4ED");
        p.badgeText = QColor("#7B4D65");
        p.linkColor = QColor("#DB2777");
        p.actionHoverBg = QColor(190, 24, 93, 18);
    } else {
        // Default: dusk_blue (QcClip signature Dusk Blue)
        p.presetId = QStringLiteral("dusk_blue");
        p.dark = true;
        p.windowBg = QColor("#0F172A");
        p.windowBorder = QColor("#263552");
        p.surfaceBg = QColor("#152038");
        p.cardBg = QColor("#1A2640");
        p.cardHoverBg = QColor("#223254");
        p.cardSelectedBg = QColor("#213B63");
        p.cardBorder = QColor("#27395B");
        p.cardSelectedBorder = QColor("#38BDF8");
        p.textPrimary = QColor("#F1F5F9");
        p.textSecondary = QColor("#9DB2CE");
        p.textMuted = QColor("#6B82A3");
        p.accent = QColor("#38BDF8");
        p.accentHover = QColor("#0EA5E9");
        p.accentSoft = QColor(56, 189, 248, 36);
        p.pinColor = QColor("#38BDF8");
        p.favColor = QColor("#FBBF24");
        p.noteColor = QColor("#93C5FD");
        p.dangerColor = QColor("#F87171");
        p.badgeBg = QColor("#243656");
        p.badgeText = QColor("#C5D7EE");
        p.linkColor = QColor("#60A5FA");
        p.actionHoverBg = QColor(255, 255, 255, 22);
    }

    return p;
}

QPair<QColor, QColor> tagColors(const QString &tag, bool dark)
{
    static const QColor darkBgs[6] = {
        QColor(56, 189, 248, 45),
        QColor(167, 139, 250, 45),
        QColor(52, 211, 153, 45),
        QColor(251, 191, 36, 45),
        QColor(244, 114, 182, 45),
        QColor(251, 146, 60, 45)
    };
    static const QColor darkFgs[6] = {
        QColor("#7DD3FC"),
        QColor("#C4B5FD"),
        QColor("#6EE7B7"),
        QColor("#FDE68A"),
        QColor("#F9A8D4"),
        QColor("#FDBA74")
    };
    static const QColor lightBgs[6] = {
        QColor("#E0F2FE"),
        QColor("#EDE9FE"),
        QColor("#D1FAE5"),
        QColor("#FEF3C7"),
        QColor("#FCE7F3"),
        QColor("#FFEDD5")
    };
    static const QColor lightFgs[6] = {
        QColor("#0369A1"),
        QColor("#6D28D9"),
        QColor("#047857"),
        QColor("#B45309"),
        QColor("#BE185D"),
        QColor("#C2410C")
    };

    const uint idx = qHash(tag) % 6u;
    return dark ? qMakePair(darkBgs[idx], darkFgs[idx])
                : qMakePair(lightBgs[idx], lightFgs[idx]);
}

QString buildWindowStyleSheet(const ThemePalette &p, int radius, bool hasBgImage)
{
    const QString scrollHandle = p.dark ? "#354666" : "#C5CEDE";
    const QString scrollHandleHover = p.dark ? "#4C628A" : "#9BA8BF";
    const QString inputBg = hasBgImage
        ? (p.dark ? "rgba(22, 30, 48, 210)" : "rgba(255, 255, 255, 220)")
        : p.cardBg.name();
    const QString rootBg = hasBgImage ? "transparent" : p.windowBg.name();
    const QString pillBg = p.badgeBg.name();
    const QString pillHover = p.cardHoverBg.name();
    const QString accentText = p.dark && p.accent.lightness() > 165 ? "#0B1220" : "#FFFFFF";

    return QString(R"(
        QWidget#rootContainer {
            background-color: %1;
            border: 1px solid %2;
            border-radius: %14px;
        }
        QLabel#titleLabel {
            color: %3;
            font-size: 14px;
            font-weight: 700;
            letter-spacing: 0.3px;
        }
        QLabel#countLabel {
            color: %4;
            font-size: 11px;
            font-weight: 600;
            background-color: %9;
            border-radius: 8px;
            padding: 2px 8px;
        }
        QLabel#footerHint {
            color: %5;
            font-size: 11px;
        }
        QToolButton#headerBtn {
            color: %4;
            background: transparent;
            border: none;
            border-radius: 8px;
            padding: 0px;
        }
        QToolButton#headerBtn:hover {
            background-color: %10;
            color: %3;
        }
        QToolButton#headerBtn:checked {
            background-color: %6;
            color: %13;
        }
        QToolButton#headerCloseBtn {
            color: %4;
            background: transparent;
            border: none;
            border-radius: 8px;
            padding: 0px;
        }
        QToolButton#headerCloseBtn:hover {
            background-color: %7;
            color: #FFFFFF;
        }
        QFrame#searchBox {
            background-color: %8;
            border: 1.2px solid %2;
            border-radius: 10px;
        }
        QFrame#searchBox[focused="true"] {
            border: 1.6px solid %6;
        }
        QLineEdit#searchInput {
            background: transparent;
            color: %3;
            border: none;
            padding: 0px;
            margin: 0px;
            font-size: 13px;
            selection-background-color: %6;
            selection-color: %13;
        }
        QPushButton#filterPill {
            background-color: %9;
            color: %4;
            border: none;
            border-radius: 13px;
            padding: 0px 12px;
            min-height: 26px;
            max-height: 26px;
            font-size: 12px;
            font-weight: 500;
        }
        QPushButton#filterPill:hover {
            background-color: %10;
            color: %3;
        }
        QPushButton#filterPill:checked {
            background-color: %6;
            color: %13;
            font-weight: 700;
        }
        QComboBox#tagFilterCombo {
            background-color: %9;
            color: %4;
            border: none;
            border-radius: 10px;
            padding: 3px 10px;
            font-size: 11px;
            min-width: 68px;
        }
        QComboBox#tagFilterCombo:hover {
            background-color: %10;
            color: %3;
        }
        QComboBox#tagFilterCombo::drop-down {
            border: none;
            width: 16px;
        }
        QComboBox#tagFilterCombo QAbstractItemView {
            background-color: %8;
            color: %3;
            border: 1px solid %2;
            selection-background-color: %6;
            selection-color: %13;
        }
        QPushButton#clearBtn {
            background: transparent;
            color: %5;
            border: none;
            border-radius: 6px;
            padding: 3px 8px;
            font-size: 11px;
        }
        QPushButton#clearBtn:hover {
            background-color: %10;
            color: %7;
        }
        QListView#clipList {
            background: transparent;
            border: none;
            outline: none;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 6px;
            margin: 2px 0px;
        }
        QScrollBar::handle:vertical {
            background: %11;
            border-radius: 3px;
            min-height: 28px;
        }
        QScrollBar::handle:vertical:hover {
            background: %12;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
            height: 0px;
        }
        QMenu {
            background-color: %8;
            color: %3;
            border: 1px solid %2;
            border-radius: 10px;
            padding: 5px;
        }
        QMenu::item {
            padding: 6px 18px;
            border-radius: 6px;
            font-size: 12px;
        }
        QMenu::item:selected {
            background-color: %6;
            color: %13;
        }
        QMenu::separator {
            height: 1px;
            background: %2;
            margin: 4px 8px;
        }
    )")
        .arg(rootBg)                     // %1
        .arg(p.windowBorder.name())      // %2
        .arg(p.textPrimary.name())       // %3
        .arg(p.textSecondary.name())     // %4
        .arg(p.textMuted.name())         // %5
        .arg(p.accent.name())            // %6
        .arg(p.dangerColor.name())       // %7
        .arg(inputBg)                    // %8
        .arg(pillBg)                     // %9
        .arg(pillHover)                  // %10
        .arg(scrollHandle)               // %11
        .arg(scrollHandleHover)          // %12
        .arg(accentText)                 // %13
        .arg(radius);                    // %14
}

QString buildDialogStyleSheet(const ThemePalette &p)
{
    const QString accentText = p.dark && p.accent.lightness() > 165 ? "#0B1220" : "#FFFFFF";
    return QString(R"(
        QDialog {
            background-color: %1;
            color: %3;
        }
        QWidget#sidebarPanel {
            background-color: %2;
            border-right: 1px solid %5;
        }
        QPushButton#navBtn {
            background: transparent;
            color: %4;
            border: none;
            outline: none;
            border-radius: 9px;
            padding: 0px 12px;
            text-align: left;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton#navBtn:focus {
            border: none;
            outline: none;
        }
        QFrame#statTile {
            background-color: %9;
            border: none;
            border-radius: 10px;
        }
        QFrame#statTile QLabel {
            background: transparent;
            border: none;
        }
        QPushButton#navBtn:hover {
            background-color: %7;
            color: %3;
        }
        QPushButton#navBtn:checked {
            background-color: %6;
            color: %11;
            font-weight: 700;
        }
        QScrollArea#settingsScroll {
            background: transparent;
            border: none;
        }
        QWidget#settingsScrollContent {
            background: transparent;
        }
        QFrame#rowDivider {
            background-color: %5;
            max-height: 1px;
            min-height: 1px;
            border: none;
        }
        QGroupBox, QFrame#cardFrame {
            background-color: %8;
            border: 1px solid %5;
            border-radius: 12px;
        }
        QLabel {
            color: %3;
            background: transparent;
        }
        QLabel#mutedLabel {
            color: %4;
            font-size: 12px;
        }
        QLabel#rowTitle {
            color: %3;
            font-size: 13px;
            font-weight: 600;
        }
        QLabel#rowSubtitle {
            color: %4;
            font-size: 11px;
        }
        QLabel#sectionTitle {
            color: %3;
            font-size: 16px;
            font-weight: 700;
        }
        QLabel#versionPill {
            background-color: %9;
            color: %4;
            border-radius: 8px;
            padding: 4px 10px;
            font-size: 11px;
            font-weight: 600;
        }
        QLineEdit, QPlainTextEdit, QTextEdit, QComboBox {
            background-color: %2;
            color: %3;
            border: 1px solid %5;
            border-radius: 8px;
            padding: 0px 10px;
            min-height: 34px;
            font-size: 13px;
            selection-background-color: %6;
            selection-color: %11;
        }
        QPlainTextEdit, QTextEdit {
            padding: 8px 10px;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus {
            border: 1.5px solid %6;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
        }
        QComboBox QAbstractItemView {
            background-color: %8;
            color: %3;
            border: 1px solid %5;
            border-radius: 8px;
            padding: 4px;
            selection-background-color: %6;
            selection-color: %11;
        }
        QCheckBox {
            color: %3;
            spacing: 8px;
            font-size: 13px;
        }
        QPushButton {
            background-color: %9;
            color: %3;
            border: 1px solid %5;
            outline: none;
            border-radius: 8px;
            padding: 0px 14px;
            min-height: 32px;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: %7;
        }
        QPushButton#primaryBtn {
            background-color: %6;
            color: %11;
            border: none;
            min-height: 34px;
            padding: 0px 18px;
        }
        QPushButton#primaryBtn:hover {
            background-color: %10;
        }
        QPushButton#dangerBtn {
            background-color: transparent;
            color: %12;
            border: 1px solid %12;
        }
        QPushButton#dangerBtn:hover {
            background-color: %12;
            color: #FFFFFF;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 6px;
            margin: 2px 0px;
        }
        QScrollBar::handle:vertical {
            background: %5;
            border-radius: 3px;
            min-height: 28px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
            height: 0px;
        }
        QTabWidget::pane {
            border: 1px solid %5;
            border-radius: 8px;
            background-color: %8;
        }
        QTabBar::tab {
            background-color: %9;
            color: %4;
            padding: 6px 14px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            margin-right: 3px;
            font-size: 12px;
        }
        QTabBar::tab:selected {
            background-color: %6;
            color: %11;
            font-weight: 700;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: %9;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: %6;
            width: 16px;
            height: 16px;
            margin: -5px 0;
            border-radius: 8px;
        }
    )")
        .arg(p.windowBg.name())          // %1
        .arg(p.surfaceBg.name())         // %2
        .arg(p.textPrimary.name())       // %3
        .arg(p.textSecondary.name())     // %4
        .arg(p.windowBorder.name())      // %5
        .arg(p.accent.name())            // %6
        .arg(p.cardHoverBg.name())       // %7
        .arg(p.cardBg.name())            // %8
        .arg(p.badgeBg.name())           // %9
        .arg(p.accentHover.name())       // %10
        .arg(accentText)                 // %11
        .arg(p.dangerColor.name());      // %12
}

} // namespace qclip
