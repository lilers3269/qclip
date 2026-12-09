#pragma once

#include "ui/theme.h"

#include <QStyledItemDelegate>

namespace qclip {

class ClipListModel;

enum class CardAction {
    None = 0,
    Pin,
    Favorite,
    Delete
};

class ClipItemDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit ClipItemDelegate(ClipListModel *model, QObject *parent = nullptr);

    void setPalette(const ThemePalette &palette);
    void setHoveredRow(int row);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;

    CardAction hitTestAction(const QRect &itemRect, const QPoint &pos) const;

private:
    static QRect pinButtonRect(const QRect &cardRect);
    static QRect favButtonRect(const QRect &cardRect);
    static QRect delButtonRect(const QRect &cardRect);
    static QString formatRelativeTime(qint64 epochMs);
    static QString formatByteSize(qint64 bytes);
    static void drawPinIcon(QPainter *p, const QRect &r, const QColor &color, bool filled);
    static void drawStarIcon(QPainter *p, const QRect &r, const QColor &color, bool filled);
    static void drawDeleteIcon(QPainter *p, const QRect &r, const QColor &color);

    ClipListModel *m_model;
    ThemePalette m_palette;
    int m_hoveredRow = -1;
};

} // namespace qclip
