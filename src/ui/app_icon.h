#pragma once

#include <QIcon>
#include <QLinearGradient>
#include <QPainter>
#include <QPixmap>

namespace qclip {

inline QPixmap createAppPixmap(int logicalSize, qreal dpr = 2.0)
{
    const int px = static_cast<int>(logicalSize * dpr);
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal s = static_cast<qreal>(logicalSize);
    const qreal pad = s * 0.04;
    QRectF bg(pad, pad, s - 2 * pad, s - 2 * pad);

    QLinearGradient grad(bg.topLeft(), bg.bottomRight());
    grad.setColorAt(0.0, QColor("#38BDF8"));
    grad.setColorAt(0.5, QColor("#3B82F6"));
    grad.setColorAt(1.0, QColor("#6366F1"));
    p.setPen(Qt::NoPen);
    p.setBrush(grad);
    p.drawRoundedRect(bg, s * 0.24, s * 0.24);

    // Subtle inner highlight
    p.setPen(QPen(QColor(255, 255, 255, 55), s * 0.03));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(bg.adjusted(s * 0.02, s * 0.02, -s * 0.02, -s * 0.02), s * 0.22, s * 0.22);

    // Clipboard body
    p.setPen(Qt::NoPen);
    QRectF board(s * 0.26, s * 0.27, s * 0.48, s * 0.53);
    p.setBrush(QColor(255, 255, 255, 245));
    p.drawRoundedRect(board, s * 0.09, s * 0.09);

    // Clipboard clip top
    QRectF clip(s * 0.37, s * 0.17, s * 0.26, s * 0.14);
    p.setBrush(QColor("#E0F2FE"));
    p.drawRoundedRect(clip, s * 0.05, s * 0.05);

    // Three sleek content bars
    p.setBrush(QColor("#2563EB"));
    p.drawRoundedRect(QRectF(s * 0.34, s * 0.42, s * 0.32, s * 0.065), s * 0.032, s * 0.032);
    p.setBrush(QColor("#6366F1"));
    p.drawRoundedRect(QRectF(s * 0.34, s * 0.54, s * 0.25, s * 0.065), s * 0.032, s * 0.032);
    p.setBrush(QColor("#93C5FD"));
    p.drawRoundedRect(QRectF(s * 0.34, s * 0.66, s * 0.18, s * 0.065), s * 0.032, s * 0.032);

    p.end();
    return pm;
}

inline QIcon createAppIcon(int baseSize = 64)
{
    Q_UNUSED(baseSize);
    QIcon icon;
    icon.addPixmap(createAppPixmap(24, 2.0));
    icon.addPixmap(createAppPixmap(32, 2.0));
    icon.addPixmap(createAppPixmap(64, 2.0));
    return icon;
}

} // namespace qclip
