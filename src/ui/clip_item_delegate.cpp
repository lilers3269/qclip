#include "ui/clip_item_delegate.h"
#include "core/clip_item.h"
#include "ui/clip_list_model.h"

#include <QDateTime>
#include <QFileInfo>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <cmath>

namespace qclip {

ClipItemDelegate::ClipItemDelegate(ClipListModel *model, QObject *parent)
    : QStyledItemDelegate(parent)
    , m_model(model)
    , m_palette(getThemePalette(true))
{
}

void ClipItemDelegate::setPalette(const ThemePalette &palette)
{
    m_palette = palette;
}

void ClipItemDelegate::setHoveredRow(int row)
{
    m_hoveredRow = row;
}

QSize ClipItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);
    return QSize(0, 92);
}

QRect ClipItemDelegate::delButtonRect(const QRect &cardRect)
{
    return QRect(cardRect.right() - 26, cardRect.top() + 7, 20, 20);
}

QRect ClipItemDelegate::favButtonRect(const QRect &cardRect)
{
    return QRect(cardRect.right() - 50, cardRect.top() + 7, 20, 20);
}

QRect ClipItemDelegate::pinButtonRect(const QRect &cardRect)
{
    return QRect(cardRect.right() - 74, cardRect.top() + 7, 20, 20);
}

CardAction ClipItemDelegate::hitTestAction(const QRect &itemRect, const QPoint &pos) const
{
    const QRect cardRect = itemRect.adjusted(4, 3, -4, -3);
    if (delButtonRect(cardRect).contains(pos)) return CardAction::Delete;
    if (favButtonRect(cardRect).contains(pos)) return CardAction::Favorite;
    if (pinButtonRect(cardRect).contains(pos)) return CardAction::Pin;
    return CardAction::None;
}

QString ClipItemDelegate::formatRelativeTime(qint64 epochMs)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 diffSec = (now - epochMs) / 1000;
    if (diffSec < 45) return QStringLiteral("刚刚");
    if (diffSec < 3600) return QStringLiteral("%1分钟前").arg(diffSec / 60);
    if (diffSec < 86400) return QStringLiteral("%1小时前").arg(diffSec / 3600);

    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(epochMs);
    if (dt.date().year() == QDate::currentDate().year()) {
        return dt.toString("MM-dd HH:mm");
    }
    return dt.toString("yyyy-MM-dd");
}

QString ClipItemDelegate::formatByteSize(qint64 bytes)
{
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

void ClipItemDelegate::drawPinIcon(QPainter *p, const QRect &r, const QColor &color, bool filled)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(filled ? color : Qt::NoBrush);

    const QPointF c = r.center();
    // Simple crisp pushpin silhouette
    QRectF head(c.x() - 3.5, c.y() - 5.5, 7.0, 6.0);
    p->drawRoundedRect(head, 2.0, 2.0);
    p->drawLine(QPointF(c.x() - 5.0, c.y() + 1.0), QPointF(c.x() + 5.0, c.y() + 1.0));
    p->drawLine(QPointF(c.x(), c.y() + 1.0), QPointF(c.x(), c.y() + 6.0));
    p->restore();
}

void ClipItemDelegate::drawStarIcon(QPainter *p, const QRect &r, const QColor &color, bool filled)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(filled ? color : Qt::NoBrush);

    const QPointF c = r.center();
    const qreal outerR = 6.2;
    const qreal innerR = 2.7;
    QPolygonF star;
    constexpr qreal kPi = 3.14159265358979323846;
    for (int i = 0; i < 10; ++i) {
        const qreal angle = (-90.0 + i * 36.0) * kPi / 180.0;
        const qreal rad = (i % 2 == 0) ? outerR : innerR;
        star << QPointF(c.x() + std::cos(angle) * rad, c.y() + std::sin(angle) * rad);
    }
    p->drawPolygon(star);
    p->restore();
}

void ClipItemDelegate::drawDeleteIcon(QPainter *p, const QRect &r, const QColor &color)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.6, Qt::SolidLine, Qt::RoundCap);
    p->setPen(pen);
    const QPointF c = r.center();
    p->drawLine(QPointF(c.x() - 4.0, c.y() - 4.0), QPointF(c.x() + 4.0, c.y() + 4.0));
    p->drawLine(QPointF(c.x() + 4.0, c.y() - 4.0), QPointF(c.x() - 4.0, c.y() + 4.0));
    p->restore();
}

void ClipItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    const ClipItem *item = m_model->itemAt(index.row());
    if (!item) return;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const bool selected = (option.state & QStyle::State_Selected) != 0;
    const bool hovered = (index.row() == m_hoveredRow) || ((option.state & QStyle::State_MouseOver) != 0);

    const QRect cardRect = option.rect.adjusted(4, 3, -4, -3);

    // Card background + border
    QColor bg = m_palette.cardBg;
    QColor border = m_palette.cardBorder;
    if (selected) {
        bg = m_palette.cardSelectedBg;
        border = m_palette.cardSelectedBorder;
    } else if (hovered) {
        bg = m_palette.cardHoverBg;
    }

    painter->setPen(QPen(border, 1.0));
    painter->setBrush(bg);
    painter->drawRoundedRect(cardRect, 9.0, 9.0);

    // Left pin accent strip
    if (item->pinned) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(m_palette.pinColor);
        painter->drawRoundedRect(QRectF(cardRect.left() + 1.5, cardRect.top() + 10, 3.0, cardRect.height() - 20), 1.5, 1.5);
    }

    // Index badge for rows 0..8 (quick keys 1-9)
    int contentLeft = cardRect.left() + 12;
    if (index.row() < 9) {
        QRect idxRect(cardRect.left() + 10, cardRect.top() + 9, 18, 18);
        painter->setPen(Qt::NoPen);
        painter->setBrush(selected ? m_palette.accent : m_palette.badgeBg);
        painter->drawRoundedRect(idxRect, 5.0, 5.0);

        QFont idxFont = option.font;
        idxFont.setPixelSize(11);
        idxFont.setBold(true);
        painter->setFont(idxFont);
        painter->setPen(selected ? Qt::white : m_palette.badgeText);
        painter->drawText(idxRect, Qt::AlignCenter, QString::number(index.row() + 1));

        contentLeft = idxRect.right() + 9;
    }

    // Quick action buttons (top-right)
    const QRect pRect = pinButtonRect(cardRect);
    const QRect fRect = favButtonRect(cardRect);
    const QRect dRect = delButtonRect(cardRect);

    if (hovered || item->pinned) {
        drawPinIcon(painter, pRect, item->pinned ? m_palette.pinColor : m_palette.textMuted, item->pinned);
    }
    if (hovered || item->favorite) {
        drawStarIcon(painter, fRect, item->favorite ? m_palette.favColor : m_palette.textMuted, item->favorite);
    }
    if (hovered) {
        drawDeleteIcon(painter, dRect, m_palette.dangerColor);
    }

    const int contentRight = (hovered || item->pinned || item->favorite)
        ? (cardRect.right() - 80)
        : (cardRect.right() - 14);
    const QRect contentRect(contentLeft, cardRect.top() + 8, qMax(40, contentRight - contentLeft), 52);

    // Content preview by type
    QFont bodyFont = option.font;
    bodyFont.setPixelSize(13);
    painter->setFont(bodyFont);

    if (item->type == ClipType::Image) {
        const QPixmap thumb = m_model->thumbnailFor(*item);
        const QRect thumbBox(contentRect.left(), contentRect.top(), 84, 50);
        painter->setPen(QPen(m_palette.cardBorder, 1.0));
        painter->setBrush(m_palette.badgeBg);
        painter->drawRoundedRect(thumbBox, 6.0, 6.0);

        if (!thumb.isNull()) {
            QPixmap scaled = thumb.scaled(thumbBox.size() - QSize(4, 4), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            const QPoint drawPos(
                thumbBox.left() + (thumbBox.width() - scaled.width()) / 2,
                thumbBox.top() + (thumbBox.height() - scaled.height()) / 2);
            QPainterPath clipPath;
            clipPath.addRoundedRect(thumbBox.adjusted(2, 2, -2, -2), 4.0, 4.0);
            painter->save();
            painter->setClipPath(clipPath);
            painter->drawPixmap(drawPos, scaled);
            painter->restore();
        }

        const QRect infoRect(thumbBox.right() + 10, contentRect.top() + 4,
                             qMax(20, contentRect.right() - thumbBox.right() - 10), 42);
        painter->setPen(m_palette.textPrimary);
        painter->drawText(QRect(infoRect.left(), infoRect.top(), infoRect.width(), 20),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          QStringLiteral("图片 %1 × %2").arg(item->imageWidth).arg(item->imageHeight));
        QFont subFont = option.font;
        subFont.setPixelSize(11);
        painter->setFont(subFont);
        painter->setPen(m_palette.textSecondary);
        painter->drawText(QRect(infoRect.left(), infoRect.top() + 22, infoRect.width(), 18),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          formatByteSize(item->byteSize));
    } else if (item->type == ClipType::Color) {
        const QColor swatch(item->text.trimmed());
        const QRect swatchRect(contentRect.left(), contentRect.top() + 8, 34, 34);
        painter->setPen(QPen(m_palette.cardBorder, 1.0));
        painter->setBrush(swatch.isValid() ? swatch : m_palette.accent);
        painter->drawRoundedRect(swatchRect, 7.0, 7.0);

        QFont monoFont = option.font;
        monoFont.setPixelSize(14);
        monoFont.setBold(true);
        painter->setFont(monoFont);
        painter->setPen(m_palette.textPrimary);
        painter->drawText(QRect(swatchRect.right() + 10, contentRect.top() + 6,
                                qMax(20, contentRect.right() - swatchRect.right() - 10), 22),
                          Qt::AlignLeft | Qt::AlignVCenter, item->text.trimmed().toUpper());

        QFont subFont = option.font;
        subFont.setPixelSize(11);
        painter->setFont(subFont);
        painter->setPen(m_palette.textSecondary);
        if (swatch.isValid()) {
            painter->drawText(QRect(swatchRect.right() + 10, contentRect.top() + 28,
                                    qMax(20, contentRect.right() - swatchRect.right() - 10), 18),
                              Qt::AlignLeft | Qt::AlignVCenter,
                              QString("RGB(%1, %2, %3)").arg(swatch.red()).arg(swatch.green()).arg(swatch.blue()));
        }
    } else if (item->type == ClipType::Files) {
        const QStringList paths = item->text.split('\n', QString::SkipEmptyParts);
        const QString firstPath = paths.isEmpty() ? item->text : paths.first();
        const QFileInfo fi(firstPath);
        QString title = fi.fileName().isEmpty() ? firstPath : fi.fileName();
        if (paths.size() > 1) {
            title += QStringLiteral("  等 %1 个文件").arg(paths.size());
        }

        QFont boldFont = bodyFont;
        boldFont.setBold(true);
        painter->setFont(boldFont);
        painter->setPen(m_palette.textPrimary);
        const QFontMetrics fm(boldFont);
        painter->drawText(QRect(contentRect.left(), contentRect.top() + 2, contentRect.width(), 22),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          fm.elidedText(title, Qt::ElideRight, contentRect.width()));

        QFont subFont = option.font;
        subFont.setPixelSize(11);
        painter->setFont(subFont);
        painter->setPen(m_palette.textSecondary);
        const QFontMetrics sfm(subFont);
        painter->drawText(QRect(contentRect.left(), contentRect.top() + 26, contentRect.width(), 20),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          sfm.elidedText(firstPath, Qt::ElideMiddle, contentRect.width()));
    } else {
        // Text or Link
        QString preview = item->text.left(280);
        preview.replace("\r\n", "\n");
        preview.replace('\r', '\n');
        preview.replace('\t', "  ");
        preview = preview.trimmed();

        painter->setPen(item->type == ClipType::Link ? m_palette.linkColor : m_palette.textPrimary);
        painter->save();
        painter->setClipRect(contentRect);
        painter->drawText(contentRect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, preview);
        painter->restore();
    }

    // Bottom metadata row
    QFont metaFont = option.font;
    metaFont.setPixelSize(11);
    painter->setFont(metaFont);
    const QFontMetrics mfm(metaFont);

    const int metaY = cardRect.bottom() - 21;
    QString typeLabel;
    switch (item->type) {
    case ClipType::Image: typeLabel = QStringLiteral("图片"); break;
    case ClipType::Files: typeLabel = QStringLiteral("文件"); break;
    case ClipType::Color: typeLabel = QStringLiteral("颜色"); break;
    case ClipType::Link:  typeLabel = QStringLiteral("链接"); break;
    default:              typeLabel = QStringLiteral("文本"); break;
    }

    QString leftMeta = typeLabel;
    if (!item->sourceApp.isEmpty()) {
        leftMeta += " · " + item->sourceApp;
    }
    if (item->type == ClipType::Text || item->type == ClipType::Link) {
        leftMeta += QStringLiteral(" · %1 字").arg(item->text.size());
    }

    const QString timeStr = formatRelativeTime(item->updatedAt);
    const int timeW = mfm.boundingRect(timeStr).width() + 6;
    const int leftAvail = qMax(40, cardRect.right() - 12 - timeW - contentLeft - 8);

    painter->setPen(m_palette.textMuted);
    painter->drawText(QRect(contentLeft, metaY, leftAvail, 16),
                      Qt::AlignLeft | Qt::AlignVCenter,
                      mfm.elidedText(leftMeta, Qt::ElideRight, leftAvail));
    painter->drawText(QRect(cardRect.right() - 12 - timeW, metaY, timeW, 16),
                      Qt::AlignRight | Qt::AlignVCenter, timeStr);

    painter->restore();
}

} // namespace qclip
