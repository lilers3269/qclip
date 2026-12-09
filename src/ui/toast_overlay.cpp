#include "ui/toast_overlay.h"

#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QTimer>

namespace qclip {

ToastOverlay::ToastOverlay(QWidget *parent)
    : QLabel(parent)
    , m_palette(getThemePalette(QStringLiteral("dusk_blue")))
{
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAlignment(Qt::AlignCenter);
    hide();

    m_opacity = new QGraphicsOpacityEffect(this);
    m_opacity->setOpacity(0.0);
    setGraphicsEffect(m_opacity);

    m_fadeAnim = new QPropertyAnimation(m_opacity, "opacity", this);
    connect(m_fadeAnim, &QPropertyAnimation::finished, this, [this]() {
        if (m_opacity->opacity() <= 0.01) {
            hide();
        }
    });

    m_hideTimer = new QTimer(this);
    m_hideTimer->setSingleShot(true);
    connect(m_hideTimer, &QTimer::timeout, this, [this]() {
        m_fadeAnim->stop();
        m_fadeAnim->setDuration(220);
        m_fadeAnim->setStartValue(m_opacity->opacity());
        m_fadeAnim->setEndValue(0.0);
        m_fadeAnim->start();
    });

    setPalette(m_palette);
}

void ToastOverlay::setPalette(const ThemePalette &palette)
{
    m_palette = palette;
    const QString bg = palette.dark ? "rgba(15, 23, 42, 235)" : "rgba(24, 32, 48, 228)";
    setStyleSheet(QString(
        "QLabel {"
        "  background-color: %1;"
        "  color: #FFFFFF;"
        "  border: 1px solid %2;"
        "  border-radius: 14px;"
        "  padding: 6px 14px;"
        "  font-size: 12px;"
        "  font-weight: 600;"
        "}"
    ).arg(bg, palette.accent.name()));
}

void ToastOverlay::showMessage(const QString &text, bool animated, int durationMs)
{
    if (!parentWidget()) return;
    setText(text);
    adjustSize();
    const int w = qMin(parentWidget()->width() - 32, sizeHint().width() + 8);
    const int h = sizeHint().height();
    const int x = (parentWidget()->width() - w) / 2;
    const int y = parentWidget()->height() - h - 42;
    setGeometry(x, y, w, h);
    raise();
    show();

    m_hideTimer->stop();
    m_fadeAnim->stop();

    if (animated) {
        m_opacity->setOpacity(0.0);
        m_fadeAnim->setDuration(150);
        m_fadeAnim->setStartValue(0.0);
        m_fadeAnim->setEndValue(1.0);
        m_fadeAnim->start();
    } else {
        m_opacity->setOpacity(1.0);
    }

    m_hideTimer->start(durationMs);
}

} // namespace qclip
