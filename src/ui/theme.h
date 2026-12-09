#pragma once

#include <QColor>
#include <QList>
#include <QPair>
#include <QString>

namespace qclip {

struct ThemeInfo {
    QString id;
    QString name;
    bool dark;
    QColor previewBg;
    QColor previewCard;
    QColor previewAccent;
};

struct ThemePalette {
    QString presetId;
    bool dark = true;
    QColor windowBg;
    QColor windowBorder;
    QColor surfaceBg;
    QColor cardBg;
    QColor cardHoverBg;
    QColor cardSelectedBg;
    QColor cardBorder;
    QColor cardSelectedBorder;
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor accent;
    QColor accentHover;
    QColor accentSoft;
    QColor pinColor;
    QColor favColor;
    QColor noteColor;
    QColor dangerColor;
    QColor badgeBg;
    QColor badgeText;
    QColor linkColor;
    QColor actionHoverBg;
};

QList<ThemeInfo> availableThemes();
ThemePalette getThemePalette(const QString &presetId);
ThemePalette getThemePalette(bool dark);
QPair<QColor, QColor> tagColors(const QString &tag, bool dark); // (bg, fg)
QString buildWindowStyleSheet(const ThemePalette &p, int radius = 14, bool hasBgImage = false);
QString buildDialogStyleSheet(const ThemePalette &p);

} // namespace qclip
