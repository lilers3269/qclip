#pragma once

#include <QColor>
#include <QString>

namespace qclip {

struct ThemePalette {
    bool dark = true;
    QColor windowBg;
    QColor windowBorder;
    QColor cardBg;
    QColor cardHoverBg;
    QColor cardSelectedBg;
    QColor cardBorder;
    QColor cardSelectedBorder;
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor accent;
    QColor accentSoft;
    QColor pinColor;
    QColor favColor;
    QColor dangerColor;
    QColor badgeBg;
    QColor badgeText;
    QColor linkColor;
};

ThemePalette getThemePalette(bool dark);
QString buildWindowStyleSheet(const ThemePalette &p);

} // namespace qclip
