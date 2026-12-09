#pragma once

#include <QIcon>
#include <QLinearGradient>
#include <QPainter>
#include <QPixmap>

namespace qclip {

inline QIcon createAppIcon(int size = 64)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal s = static_cast<qreal>(size);
    const qreal pad = s * 0.08;
    QRectF bg(pad, pad, s - 2 * pad, s - 2 * pad);

    QLinearGradient grad(bg.topLeft(), bg.bottomRight());
    grad.setColorAt(0.0, QColor("#3B82F6"));
    grad.setColorAt(1.0, QColor("#6366F1"));
    p.setPen(Qt::NoPen);
    p.setBrush(grad);
    p.drawRoundedRect(bg, s * 0.22, s * 0.22);

    // Clipboard body
    QRectF board(s * 0.27, s * 0.26, s * 0.46, s * 0.54);
    p.setBrush(QColor(255, 255, 255, 235));
    p.drawRoundedRect(board, s * 0.08, s * 0.08);

    // Clipboard clip top
    QRectF clip(s * 0.37, s * 0.18, s * 0.26, s * 0.13);
    p.setBrush(QColor("#E0E7FF"));
    p.drawRoundedRect(clip, s * 0.05, s * 0.05);

    // Three content lines
    p.setBrush(QColor("#3B82F6"));
    p.drawRoundedRect(QRectF(s * 0.35, s * 0.41, s * 0.30, s * 0.06), s * 0.03, s * 0.03);
    p.setBrush(QColor("#6366F1"));
    p.drawRoundedRect(QRectF(s * 0.35, s * 0.53, s * 0.24, s * 0.06), s * 0.03, s * 0.03);
    p.setBrush(QColor("#93C5FD"));
    p.drawRoundedRect(QRectF(s * 0.35, s * 0.65, s * 0.18, s * 0.06), s * 0.03, s * 0.03);

    p.end();
    return QIcon(pm);
}

} // namespace qclip
