#include "ui/theme.h"

namespace qclip {

ThemePalette getThemePalette(bool dark)
{
    ThemePalette p;
    p.dark = dark;
    if (dark) {
        p.windowBg = QColor("#151821");
        p.windowBorder = QColor("#2A3040");
        p.cardBg = QColor("#1E222E");
        p.cardHoverBg = QColor("#252B3B");
        p.cardSelectedBg = QColor("#26324A");
        p.cardBorder = QColor("#2A3042");
        p.cardSelectedBorder = QColor("#4F8CFF");
        p.textPrimary = QColor("#EEF2F9");
        p.textSecondary = QColor("#A6B0C3");
        p.textMuted = QColor("#6E788E");
        p.accent = QColor("#4F8CFF");
        p.accentSoft = QColor(79, 140, 255, 38);
        p.pinColor = QColor("#38BDF8");
        p.favColor = QColor("#F59E0B");
        p.dangerColor = QColor("#F87171");
        p.badgeBg = QColor("#2A3142");
        p.badgeText = QColor("#B7C2D6");
        p.linkColor = QColor("#60A5FA");
    } else {
        p.windowBg = QColor("#F4F6FB");
        p.windowBorder = QColor("#D5DCE8");
        p.cardBg = QColor("#FFFFFF");
        p.cardHoverBg = QColor("#F0F4FC");
        p.cardSelectedBg = QColor("#E6F0FF");
        p.cardBorder = QColor("#E2E7F0");
        p.cardSelectedBorder = QColor("#2563EB");
        p.textPrimary = QColor("#182030");
        p.textSecondary = QColor("#4B5568");
        p.textMuted = QColor("#8792A4");
        p.accent = QColor("#2563EB");
        p.accentSoft = QColor(37, 99, 235, 28);
        p.pinColor = QColor("#0284C7");
        p.favColor = QColor("#D97706");
        p.dangerColor = QColor("#DC2626");
        p.badgeBg = QColor("#E9EEF7");
        p.badgeText = QColor("#4B5568");
        p.linkColor = QColor("#2563EB");
    }
    return p;
}

QString buildWindowStyleSheet(const ThemePalette &p)
{
    const QString scrollHandle = p.dark ? "#333B4F" : "#C5CEDE";
    const QString scrollHandleHover = p.dark ? "#47526D" : "#9BA8BF";
    const QString inputBg = p.dark ? "#1E222E" : "#FFFFFF";
    const QString pillBg = p.dark ? "#1E222E" : "#E7ECF5";
    const QString pillHover = p.dark ? "#2A3142" : "#DAE2F0";

    return QString(R"(
        QWidget#rootContainer {
            background-color: %1;
            border: 1px solid %2;
            border-radius: 12px;
        }
        QLabel#titleLabel {
            color: %3;
            font-size: 14px;
            font-weight: 700;
        }
        QLabel#countLabel {
            color: %4;
            font-size: 11px;
            background-color: %9;
            border-radius: 8px;
            padding: 2px 7px;
        }
        QLabel#footerHint {
            color: %5;
            font-size: 11px;
        }
        QToolButton#headerBtn {
            color: %4;
            background: transparent;
            border: none;
            border-radius: 6px;
            padding: 4px 6px;
            font-size: 13px;
        }
        QToolButton#headerBtn:hover {
            background-color: %10;
            color: %3;
        }
        QToolButton#headerBtn:checked {
            background-color: %6;
            color: #FFFFFF;
        }
        QLineEdit#searchInput {
            background-color: %8;
            color: %3;
            border: 1px solid %2;
            border-radius: 8px;
            padding: 6px 10px;
            font-size: 13px;
            selection-background-color: %6;
            selection-color: #FFFFFF;
        }
        QLineEdit#searchInput:focus {
            border: 1px solid %6;
        }
        QPushButton#filterPill {
            background-color: %9;
            color: %4;
            border: none;
            border-radius: 11px;
            padding: 4px 11px;
            font-size: 12px;
            font-weight: 500;
        }
        QPushButton#filterPill:hover {
            background-color: %10;
            color: %3;
        }
        QPushButton#filterPill:checked {
            background-color: %6;
            color: #FFFFFF;
            font-weight: 600;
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
            border-radius: 8px;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 16px;
            border-radius: 5px;
            font-size: 12px;
        }
        QMenu::item:selected {
            background-color: %6;
            color: #FFFFFF;
        }
        QMenu::separator {
            height: 1px;
            background: %2;
            margin: 4px 8px;
        }
    )")
        .arg(p.windowBg.name())          // %1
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
        .arg(scrollHandleHover);         // %12
}

} // namespace qclip
