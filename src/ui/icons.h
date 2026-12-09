#pragma once

#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <cmath>

namespace qclip {

enum class VectorIcon {
    Palette,
    Pin,
    PinFilled,
    Settings,
    Close,
    Search,
    Trash,
    Keyboard,
    Sparkles,
    Clipboard,
    Database,
    Minus,
    Plus,
    Folder,
    Download,
    Upload,
    Check,
    Sliders,
    Shield,
    Info,
    Image,
    Volume
};

// Renders crisp Retina (@2x DPR) Lucide-style stroke icons with zero font/emoji dependency
inline QPixmap renderVectorPixmap(VectorIcon icon, int logicalSize, const QColor &color, qreal strokeWidth = 1.65)
{
    const qreal dpr = 2.0;
    const int px = static_cast<int>(logicalSize * dpr);
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(logicalSize / 24.0, logicalSize / 24.0);

    QPen pen(color, strokeWidth * (24.0 / logicalSize), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (icon) {
    case VectorIcon::Palette: {
        // Minimalist color palette / swatch wheel
        QPainterPath path;
        path.addEllipse(QPointF(12, 12), 9, 9);
        p.drawPath(path);
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPointF(8.5, 9.5), 1.4, 1.4);
        p.drawEllipse(QPointF(13.5, 8.0), 1.4, 1.4);
        p.drawEllipse(QPointF(16.0, 12.0), 1.4, 1.4);
        p.drawEllipse(QPointF(12.5, 15.8), 1.7, 1.7);
        break;
    }
    case VectorIcon::Pin:
    case VectorIcon::PinFilled: {
        p.save();
        p.translate(12, 12);
        p.rotate(40);
        if (icon == VectorIcon::PinFilled) {
            p.setBrush(color);
        }
        p.drawRoundedRect(QRectF(-3.8, -8.2, 7.6, 7.2), 2.0, 2.0);
        p.drawLine(QPointF(-6.2, -1.0), QPointF(6.2, -1.0));
        p.drawLine(QPointF(0.0, -1.0), QPointF(0.0, 8.5));
        p.restore();
        break;
    }
    case VectorIcon::Settings: {
        // Clean 8-tooth Lucide gear
        p.drawEllipse(QPointF(12, 12), 3.2, 3.2);
        p.drawEllipse(QPointF(12, 12), 6.8, 6.8);
        constexpr qreal kPi = 3.14159265358979323846;
        for (int i = 0; i < 8; ++i) {
            const qreal a = i * (kPi / 4.0);
            p.drawLine(QPointF(12 + std::cos(a) * 6.8, 12 + std::sin(a) * 6.8),
                       QPointF(12 + std::cos(a) * 9.5, 12 + std::sin(a) * 9.5));
        }
        break;
    }
    case VectorIcon::Close: {
        p.drawLine(QPointF(6.5, 6.5), QPointF(17.5, 17.5));
        p.drawLine(QPointF(17.5, 6.5), QPointF(6.5, 17.5));
        break;
    }
    case VectorIcon::Search: {
        p.drawEllipse(QPointF(10.8, 10.8), 6.5, 6.5);
        p.drawLine(QPointF(15.8, 15.8), QPointF(20.0, 20.0));
        break;
    }
    case VectorIcon::Trash: {
        p.drawLine(QPointF(4.5, 7.0), QPointF(19.5, 7.0));
        p.drawRoundedRect(QRectF(9.0, 4.0, 6.0, 3.0), 1.0, 1.0);
        p.drawRoundedRect(QRectF(6.5, 7.0, 11.0, 13.0), 2.0, 2.0);
        p.drawLine(QPointF(10.0, 11.0), QPointF(10.0, 16.5));
        p.drawLine(QPointF(14.0, 11.0), QPointF(14.0, 16.5));
        break;
    }
    case VectorIcon::Keyboard: {
        p.drawRoundedRect(QRectF(3.0, 6.0, 18.0, 12.0), 2.5, 2.5);
        p.drawLine(QPointF(7.0, 10.0), QPointF(7.5, 10.0));
        p.drawLine(QPointF(11.5, 10.0), QPointF(12.5, 10.0));
        p.drawLine(QPointF(16.5, 10.0), QPointF(17.0, 10.0));
        p.drawLine(QPointF(8.0, 14.2), QPointF(16.0, 14.2));
        break;
    }
    case VectorIcon::Sparkles: {
        QPainterPath star;
        star.moveTo(12, 3.5);
        star.quadTo(12, 12, 20.5, 12);
        star.quadTo(12, 12, 12, 20.5);
        star.quadTo(12, 12, 3.5, 12);
        star.quadTo(12, 12, 12, 3.5);
        p.drawPath(star);
        break;
    }
    case VectorIcon::Clipboard: {
        p.drawRoundedRect(QRectF(5.5, 5.5, 13.0, 15.0), 2.5, 2.5);
        p.drawRoundedRect(QRectF(8.5, 3.5, 7.0, 3.5), 1.5, 1.5);
        p.drawLine(QPointF(9.0, 11.5), QPointF(15.0, 11.5));
        p.drawLine(QPointF(9.0, 15.5), QPointF(13.5, 15.5));
        break;
    }
    case VectorIcon::Database: {
        p.drawEllipse(QRectF(5.0, 4.0, 14.0, 5.0));
        p.drawLine(QPointF(5.0, 6.5), QPointF(5.0, 17.5));
        p.drawLine(QPointF(19.0, 6.5), QPointF(19.0, 17.5));
        p.drawArc(QRectF(5.0, 9.5, 14.0, 5.0), 180 * 16, 180 * 16);
        p.drawArc(QRectF(5.0, 15.0, 14.0, 5.0), 180 * 16, 180 * 16);
        break;
    }
    case VectorIcon::Minus: {
        p.drawLine(QPointF(6.0, 12.0), QPointF(18.0, 12.0));
        break;
    }
    case VectorIcon::Plus: {
        p.drawLine(QPointF(6.0, 12.0), QPointF(18.0, 12.0));
        p.drawLine(QPointF(12.0, 6.0), QPointF(12.0, 18.0));
        break;
    }
    case VectorIcon::Folder: {
        QPainterPath path;
        path.moveTo(3.5, 7.5);
        path.lineTo(3.5, 17.5);
        path.quadTo(3.5, 19.0, 5.0, 19.0);
        path.lineTo(19.0, 19.0);
        path.quadTo(20.5, 19.0, 20.5, 17.5);
        path.lineTo(20.5, 9.5);
        path.quadTo(20.5, 8.0, 19.0, 8.0);
        path.lineTo(11.5, 8.0);
        path.lineTo(9.5, 5.5);
        path.lineTo(5.0, 5.5);
        path.quadTo(3.5, 5.5, 3.5, 7.5);
        p.drawPath(path);
        break;
    }
    case VectorIcon::Download: {
        p.drawLine(QPointF(12.0, 4.5), QPointF(12.0, 15.0));
        p.drawLine(QPointF(8.0, 11.5), QPointF(12.0, 15.5));
        p.drawLine(QPointF(16.0, 11.5), QPointF(12.0, 15.5));
        p.drawLine(QPointF(5.0, 19.0), QPointF(19.0, 19.0));
        break;
    }
    case VectorIcon::Upload: {
        p.drawLine(QPointF(12.0, 15.5), QPointF(12.0, 5.0));
        p.drawLine(QPointF(8.0, 8.5), QPointF(12.0, 4.5));
        p.drawLine(QPointF(16.0, 8.5), QPointF(12.0, 4.5));
        p.drawLine(QPointF(5.0, 19.0), QPointF(19.0, 19.0));
        break;
    }
    case VectorIcon::Check: {
        p.drawLine(QPointF(5.5, 12.5), QPointF(10.0, 17.0));
        p.drawLine(QPointF(10.0, 17.0), QPointF(18.5, 7.5));
        break;
    }
    case VectorIcon::Sliders: {
        p.drawLine(QPointF(4.0, 7.0), QPointF(20.0, 7.0));
        p.drawLine(QPointF(4.0, 12.0), QPointF(20.0, 12.0));
        p.drawLine(QPointF(4.0, 17.0), QPointF(20.0, 17.0));
        p.setBrush(color);
        p.drawEllipse(QPointF(9.0, 7.0), 2.1, 2.1);
        p.drawEllipse(QPointF(15.0, 12.0), 2.1, 2.1);
        p.drawEllipse(QPointF(10.5, 17.0), 2.1, 2.1);
        break;
    }
    case VectorIcon::Shield: {
        QPainterPath path;
        path.moveTo(12.0, 3.5);
        path.lineTo(19.0, 6.5);
        path.lineTo(19.0, 12.0);
        path.quadTo(19.0, 17.5, 12.0, 20.5);
        path.quadTo(5.0, 17.5, 5.0, 12.0);
        path.lineTo(5.0, 6.5);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case VectorIcon::Info: {
        p.drawEllipse(QPointF(12.0, 12.0), 8.5, 8.5);
        p.drawLine(QPointF(12.0, 11.0), QPointF(12.0, 16.5));
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPointF(12.0, 8.0), 1.3, 1.3);
        break;
    }
    case VectorIcon::Image: {
        p.drawRoundedRect(QRectF(3.5, 4.5, 17.0, 15.0), 2.5, 2.5);
        p.drawEllipse(QPointF(9.0, 9.5), 1.6, 1.6);
        p.drawLine(QPointF(4.5, 17.5), QPointF(10.0, 12.5));
        p.drawLine(QPointF(10.0, 12.5), QPointF(13.5, 15.5));
        p.drawLine(QPointF(13.5, 15.5), QPointF(16.0, 13.0));
        p.drawLine(QPointF(16.0, 13.0), QPointF(19.5, 17.5));
        break;
    }
    case VectorIcon::Volume: {
        QPainterPath spk;
        spk.moveTo(4.0, 9.5);
        spk.lineTo(8.0, 9.5);
        spk.lineTo(12.5, 5.5);
        spk.lineTo(12.5, 18.5);
        spk.lineTo(8.0, 14.5);
        spk.lineTo(4.0, 14.5);
        spk.closeSubpath();
        p.drawPath(spk);
        p.drawArc(QRectF(13.0, 8.5, 4.5, 7.0), -60 * 16, 120 * 16);
        p.drawArc(QRectF(14.5, 6.0, 6.5, 12.0), -60 * 16, 120 * 16);
        break;
    }
    }

    p.end();
    return pm;
}

inline QIcon makeVectorIcon(VectorIcon icon, int logicalSize, const QColor &color, qreal strokeWidth = 1.65)
{
    return QIcon(renderVectorPixmap(icon, logicalSize, color, strokeWidth));
}

} // namespace qclip
