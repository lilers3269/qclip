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
    , m_palette(getThemePalette(QStringLiteral("dusk_blue")))
{
}

void ClipItemDelegate::setPalette(const ThemePalette &palette)
{
    m_palette = palette;
}

void ClipItemDelegate::setRowDensity(RowDensity density)
{
    m_density = density;
}

void ClipItemDelegate::setFontSize(int px)
{
    m_fontSize = qBound(11, px, 16);
}

void ClipItemDelegate::setHasBackgroundImage(bool hasBg)
{
    m_hasBgImage = hasBg;
}

void ClipItemDelegate::setHoverState(int row, const QPoint &viewportPos)
{
    m_hoveredRow = row;
    m_hoverPos = viewportPos;
}

QSize ClipItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);
    switch (m_density) {
    case RowDensity::Compact:  return QSize(0, 74);
    case RowDensity::Spacious: return QSize(0, 118);
    case RowDensity::Comfortable:
    default:                   return QSize(0, 96);
    }
}

QRect ClipItemDelegate::delButtonRect(const QRect &cardRect)
{
    return QRect(cardRect.right() - 27, cardRect.top() + 7, 21, 21);
}

QRect ClipItemDelegate::favButtonRect(const QRect &cardRect)
{
    return QRect(cardRect.right() - 51, cardRect.top() + 7, 21, 21);
}

QRect ClipItemDelegate::pinButtonRect(const QRect &cardRect)
{
    return QRect(cardRect.right() - 75, cardRect.top() + 7, 21, 21);
}

QRect ClipItemDelegate::detailButtonRect(const QRect &cardRect)
{
    return QRect(cardRect.right() - 99, cardRect.top() + 7, 21, 21);
}

CardAction ClipItemDelegate::hitTestAction(const QRect &itemRect, const QPoint &pos) const
{
    const QRect cardRect = itemRect.adjusted(4, 3, -4, -3);
    if (delButtonRect(cardRect).contains(pos)) return CardAction::Delete;
    if (favButtonRect(cardRect).contains(pos)) return CardAction::Favorite;
    if (pinButtonRect(cardRect).contains(pos)) return CardAction::Pin;
    if (detailButtonRect(cardRect).contains(pos)) return CardAction::Detail;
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

void ClipItemDelegate::drawDetailIcon(QPainter *p, const QRect &r, const QColor &color)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.4, Qt::SolidLine, Qt::RoundCap);
    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    const QPointF c = r.center();
    p->drawEllipse(c, 5.8, 5.8);
    p->drawLine(QPointF(c.x(), c.y() - 0.5), QPointF(c.x(), c.y() + 3.2));
    p->setBrush(color);
    p->setPen(Qt::NoPen);
    p->drawEllipse(QPointF(c.x(), c.y() - 2.8), 1.0, 1.0);
    p->restore();
}

void ClipItemDelegate::drawPinIcon(QPainter *p, const QRect &r, const QColor &color, bool filled)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(filled ? color : Qt::NoBrush);

    const QPointF c = r.center();
    QRectF head(c.x() - 3.3, c.y() - 5.2, 6.6, 5.6);
    p->drawRoundedRect(head, 1.8, 1.8);
    p->drawLine(QPointF(c.x() - 4.8, c.y() + 1.0), QPointF(c.x() + 4.8, c.y() + 1.0));
    p->drawLine(QPointF(c.x(), c.y() + 1.0), QPointF(c.x(), c.y() + 5.8));
    p->restore();
}

void ClipItemDelegate::drawStarIcon(QPainter *p, const QRect &r, const QColor &color, bool filled)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(filled ? color : Qt::NoBrush);

    const QPointF c = r.center();
    const qreal outerR = 6.0;
    const qreal innerR = 2.6;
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
    QPen pen(color, 1.55, Qt::SolidLine, Qt::RoundCap);
    p->setPen(pen);
    const QPointF c = r.center();
    p->drawLine(QPointF(c.x() - 3.8, c.y() - 3.8), QPointF(c.x() + 3.8, c.y() + 3.8));
    p->drawLine(QPointF(c.x() + 3.8, c.y() - 3.8), QPointF(c.x() - 3.8, c.y() + 3.8));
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

    // Card background + crisp border (translucent when user sets custom background image)
    QColor bg = m_palette.cardBg;
    QColor border = m_palette.cardBorder;
    if (selected) {
        bg = m_palette.cardSelectedBg;
        border = m_palette.cardSelectedBorder;
    } else if (hovered) {
        bg = m_palette.cardHoverBg;
    }
    if (m_hasBgImage) {
        bg.setAlpha(selected ? 235 : (hovered ? 220 : 198));
    }

    painter->setPen(QPen(border, selected ? 1.3 : 1.0));
    painter->setBrush(bg);
    painter->drawRoundedRect(cardRect, 10.0, 10.0);

    // Left pin accent strip
    if (item->pinned) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(m_palette.pinColor);
        painter->drawRoundedRect(QRectF(cardRect.left() + 1.5, cardRect.top() + 10, 3.2, cardRect.height() - 20), 1.6, 1.6);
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
        const QColor selTxt = (m_palette.dark && m_palette.accent.lightness() > 165) ? QColor("#0B1220") : QColor("#FFFFFF");
        painter->setPen(selected ? selTxt : m_palette.badgeText);
        painter->drawText(idxRect, Qt::AlignCenter, QString::number(index.row() + 1));

        contentLeft = idxRect.right() + 9;
    }

    // Quick action buttons (top-right): Detail / Pin / Favorite / Delete
    const QRect iRect = detailButtonRect(cardRect);
    const QRect pRect = pinButtonRect(cardRect);
    const QRect fRect = favButtonRect(cardRect);
    const QRect dRect = delButtonRect(cardRect);

    auto paintBtnBg = [&](const QRect &r) {
        if (hovered && r.contains(m_hoverPos)) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(m_palette.actionHoverBg);
            painter->drawRoundedRect(r, 5.0, 5.0);
        }
    };

    if (hovered) {
        paintBtnBg(iRect);
        drawDetailIcon(painter, iRect, m_palette.textSecondary);
    }
    if (hovered || item->pinned) {
        paintBtnBg(pRect);
        drawPinIcon(painter, pRect, item->pinned ? m_palette.pinColor : m_palette.textMuted, item->pinned);
    }
    if (hovered || item->favorite) {
        paintBtnBg(fRect);
        drawStarIcon(painter, fRect, item->favorite ? m_palette.favColor : m_palette.textMuted, item->favorite);
    }
    if (hovered) {
        paintBtnBg(dRect);
        drawDeleteIcon(painter, dRect, m_palette.dangerColor);
    }

    const int rightReserve = hovered ? 104 : ((item->pinned || item->favorite) ? 80 : 14);
    const int contentRight = cardRect.right() - rightReserve;
    const int metaY = cardRect.bottom() - 21;

    int contentTop = cardRect.top() + 8;

    // Optional note line (QcClip-style remark above content)
    if (!item->note.isEmpty() && m_density != RowDensity::Compact) {
        QFont noteFont = option.font;
        noteFont.setPixelSize(11);
        noteFont.setBold(true);
        painter->setFont(noteFont);
        painter->setPen(m_palette.noteColor);
        const QFontMetrics nfm(noteFont);
        const int noteW = qMax(40, contentRight - contentLeft);
        painter->drawText(QRect(contentLeft, contentTop, noteW, 15),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          nfm.elidedText(QStringLiteral("▸ %1").arg(item->note), Qt::ElideRight, noteW));
        contentTop += 16;
    }

    const int contentHeight = qMax(24, metaY - contentTop - 4);
    const QRect contentRect(contentLeft, contentTop, qMax(40, contentRight - contentLeft), contentHeight);

    QFont bodyFont = option.font;
    bodyFont.setPixelSize(m_fontSize);
    painter->setFont(bodyFont);

    if (item->type == ClipType::Image) {
        const QPixmap thumb = m_model->thumbnailFor(*item);
        const int thumbH = qBound(34, contentHeight, 74);
        const int thumbW = qRound(thumbH * 1.65);
        const QRect thumbBox(contentRect.left(), contentRect.top(), thumbW, thumbH);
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

        const QRect infoRect(thumbBox.right() + 10, contentRect.top() + 2,
                             qMax(20, contentRect.right() - thumbBox.right() - 10), thumbH);
        painter->setPen(m_palette.textPrimary);
        painter->drawText(QRect(infoRect.left(), infoRect.top(), infoRect.width(), 20),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          QStringLiteral("图片 %1 × %2").arg(item->imageWidth).arg(item->imageHeight));
        QFont subFont = option.font;
        subFont.setPixelSize(11);
        painter->setFont(subFont);
        painter->setPen(m_palette.textSecondary);
        painter->drawText(QRect(infoRect.left(), infoRect.top() + 20, infoRect.width(), 18),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          formatByteSize(item->byteSize));
    } else if (item->type == ClipType::Color) {
        const QColor swatch(item->text.trimmed());
        const int sw = qMin(36, contentHeight);
        const QRect swatchRect(contentRect.left(), contentRect.top() + (contentHeight - sw) / 2, sw, sw);
        painter->setPen(QPen(m_palette.cardBorder, 1.0));
        painter->setBrush(swatch.isValid() ? swatch : m_palette.accent);
        painter->drawRoundedRect(swatchRect, 8.0, 8.0);

        QFont monoFont = option.font;
        monoFont.setPixelSize(14);
        monoFont.setBold(true);
        painter->setFont(monoFont);
        painter->setPen(m_palette.textPrimary);
        painter->drawText(QRect(swatchRect.right() + 10, contentRect.top() + 2,
                                qMax(20, contentRect.right() - swatchRect.right() - 10), 22),
                          Qt::AlignLeft | Qt::AlignVCenter, item->text.trimmed().toUpper());

        if (contentHeight >= 34 && swatch.isValid()) {
            QFont subFont = option.font;
            subFont.setPixelSize(11);
            painter->setFont(subFont);
            painter->setPen(m_palette.textSecondary);
            painter->drawText(QRect(swatchRect.right() + 10, contentRect.top() + 24,
                                    qMax(20, contentRect.right() - swatchRect.right() - 10), 16),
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
        painter->drawText(QRect(contentRect.left(), contentRect.top(), contentRect.width(), 20),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          fm.elidedText(title, Qt::ElideRight, contentRect.width()));

        if (contentHeight >= 34) {
            QFont subFont = option.font;
            subFont.setPixelSize(11);
            painter->setFont(subFont);
            painter->setPen(m_palette.textSecondary);
            const QFontMetrics sfm(subFont);
            painter->drawText(QRect(contentRect.left(), contentRect.top() + 22, contentRect.width(), 18),
                              Qt::AlignLeft | Qt::AlignVCenter,
                              sfm.elidedText(firstPath, Qt::ElideMiddle, contentRect.width()));
        }
    } else {
        QString preview = item->text.left(360);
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

    // Bottom metadata row: colored tag pills + type/meta + relative time
    QFont metaFont = option.font;
    metaFont.setPixelSize(11);
    painter->setFont(metaFont);
    const QFontMetrics mfm(metaFont);

    const QString timeStr = formatRelativeTime(item->updatedAt);
    const int timeW = mfm.boundingRect(timeStr).width() + 6;
    const int metaRightLimit = cardRect.right() - 12 - timeW - 8;

    int metaX = contentLeft;

    // Draw up to 3 colored tag pills
    const QStringList tags = item->tagList();
    if (!tags.isEmpty()) {
        QFont tagFont = option.font;
        tagFont.setPixelSize(10);
        tagFont.setBold(true);
        const QFontMetrics tfm(tagFont);
        painter->setFont(tagFont);

        const int maxTags = qMin(tags.size(), 3);
        for (int i = 0; i < maxTags; ++i) {
            const QString label = "#" + tags.at(i);
            const int tw = tfm.boundingRect(label).width() + 10;
            if (metaX + tw > metaRightLimit - 36) break;
            const auto colors = tagColors(tags.at(i), m_palette.dark);
            const QRect pillRect(metaX, metaY, tw, 16);
            painter->setPen(Qt::NoPen);
            painter->setBrush(colors.first);
            painter->drawRoundedRect(pillRect, 4.0, 4.0);
            painter->setPen(colors.second);
            painter->drawText(pillRect, Qt::AlignCenter, label);
            metaX += tw + 5;
        }
        painter->setFont(metaFont);
    }

    QString typeLabel;
    switch (item->type) {
    case ClipType::Image: typeLabel = QStringLiteral("图片"); break;
    case ClipType::Files: typeLabel = QStringLiteral("文件"); break;
    case ClipType::Color: typeLabel = QStringLiteral("颜色"); break;
    case ClipType::Link:  typeLabel = QStringLiteral("链接"); break;
    default:              typeLabel = item->html.isEmpty() ? QStringLiteral("文本") : QStringLiteral("富文本"); break;
    }

    QString leftMeta = typeLabel;
    if (item->type == ClipType::Text || item->type == ClipType::Link) {
        leftMeta += QStringLiteral(" · %1字").arg(item->text.size());
    }
    if (item->copyCount > 1) {
        leftMeta += QStringLiteral(" · %1次").arg(item->copyCount);
    }
    if (!item->sourceApp.isEmpty()) {
        leftMeta += " · " + item->sourceApp;
    }

    const int leftAvail = qMax(0, metaRightLimit - metaX);
    painter->setPen(m_palette.textMuted);
    if (leftAvail > 24) {
        painter->drawText(QRect(metaX, metaY, leftAvail, 16),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          mfm.elidedText(leftMeta, Qt::ElideRight, leftAvail));
    }
    painter->drawText(QRect(cardRect.right() - 12 - timeW, metaY, timeW, 16),
                      Qt::AlignRight | Qt::AlignVCenter, timeStr);

    painter->restore();
}

} // namespace qclip
