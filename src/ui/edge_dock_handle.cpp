#include "ui/edge_dock_handle.h"
#include "platform/wayland_window_helper.h"

#include <QGuiApplication>
#include <QPainter>
#include <QScreen>

namespace qclip {

EdgeDockHandle::EdgeDockHandle(QWidget *parent)
    : QWidget(parent)
    , m_palette(getThemePalette(QStringLiteral("dusk_blue")))
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    setToolTip(QStringLiteral("移入边缘展开 QClip 剪贴板"));
}

void EdgeDockHandle::setPalette(const ThemePalette &palette)
{
    m_palette = palette;
    update();
}

void EdgeDockHandle::updateGeometryForSide(EdgeDockSide side)
{
    m_side = side;
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen) return;

    const QRect geo = screen->geometry();
    const QRect avail = screen->availableGeometry();
    int x = 0;
    int y = 0;

    if (side == EdgeDockSide::Left) {
        setFixedSize(8, 136);
        x = geo.left();
        y = avail.top() + (avail.height() - height()) / 2;
    } else if (side == EdgeDockSide::Top) {
        setFixedSize(136, 8);
        x = avail.left() + (avail.width() - width()) / 2;
        y = geo.top();
    } else {
        // Right
        setFixedSize(8, 136);
        x = geo.right() - width() + 1;
        y = avail.top() + (avail.height() - height()) / 2;
    }

    WaylandWindowHelper::moveWidget(this, x, y, true, true);
    update();
}

void EdgeDockHandle::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor barColor = m_palette.accent;
    barColor.setAlpha(m_hovered ? 235 : 155);

    QRectF r;
    if (m_side == EdgeDockSide::Left) {
        r = QRectF(0, 6, m_hovered ? 7.0 : 4.5, height() - 12);
    } else if (m_side == EdgeDockSide::Top) {
        r = QRectF(6, 0, width() - 12, m_hovered ? 7.0 : 4.5);
    } else {
        const qreal w = m_hovered ? 7.0 : 4.5;
        r = QRectF(width() - w, 6, w, height() - 12);
    }

    p.setPen(Qt::NoPen);
    p.setBrush(barColor);
    p.drawRoundedRect(r, 3.0, 3.0);
}

void EdgeDockHandle::enterEvent(QEvent *e)
{
    m_hovered = true;
    update();
    emit triggered();
    QWidget::enterEvent(e);
}

void EdgeDockHandle::leaveEvent(QEvent *e)
{
    m_hovered = false;
    update();
    QWidget::leaveEvent(e);
}

void EdgeDockHandle::mousePressEvent(QMouseEvent *e)
{
    emit triggered();
    QWidget::mousePressEvent(e);
}

} // namespace qclip
