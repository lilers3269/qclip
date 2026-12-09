#pragma once

#include "ui/theme.h"

#include <QLabel>

class QGraphicsOpacityEffect;
class QPropertyAnimation;
class QTimer;

namespace qclip {

class ToastOverlay : public QLabel {
    Q_OBJECT
public:
    explicit ToastOverlay(QWidget *parent = nullptr);

    void setPalette(const ThemePalette &palette);
    void showMessage(const QString &text, bool animated = true, int durationMs = 1500);

private:
    QGraphicsOpacityEffect *m_opacity = nullptr;
    QPropertyAnimation *m_fadeAnim = nullptr;
    QTimer *m_hideTimer = nullptr;
    ThemePalette m_palette;
};

} // namespace qclip
