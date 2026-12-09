#pragma once

#include "core/settings.h"
#include "ui/theme.h"

#include <QPoint>
#include <QStyledItemDelegate>

namespace qclip {

class ClipListModel;

enum class CardAction {
    None = 0,
    Detail,
    Pin,
    Favorite,
    Delete
};

class ClipItemDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit ClipItemDelegate(ClipListModel *model, QObject *parent = nullptr);

    void setPalette(const ThemePalette &palette);
    void setRowDensity(RowDensity density);
    void setFontSize(int px);
    void setHasBackgroundImage(bool hasBg);
    void setHoverState(int row, const QPoint &viewportPos);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;

    CardAction hitTestAction(const QRect &itemRect, const QPoint &pos) const;

private:
    static QRect detailButtonRect(const QRect &cardRect);
    static QRect pinButtonRect(const QRect &cardRect);
    static QRect favButtonRect(const QRect &cardRect);
    static QRect delButtonRect(const QRect &cardRect);
    static QString formatRelativeTime(qint64 epochMs);
    static QString formatByteSize(qint64 bytes);
    static void drawDetailIcon(QPainter *p, const QRect &r, const QColor &color);
    static void drawPinIcon(QPainter *p, const QRect &r, const QColor &color, bool filled);
    static void drawStarIcon(QPainter *p, const QRect &r, const QColor &color, bool filled);
    static void drawDeleteIcon(QPainter *p, const QRect &r, const QColor &color);

    ClipListModel *m_model;
    ThemePalette m_palette;
    RowDensity m_density = RowDensity::Comfortable;
    int m_fontSize = 13;
    bool m_hasBgImage = false;
    int m_hoveredRow = -1;
    QPoint m_hoverPos;
};

} // namespace qclip
