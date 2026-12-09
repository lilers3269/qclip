#pragma once

#include "core/settings.h"
#include "ui/theme.h"

#include <QWidget>

namespace qclip {

// Sleek 7px glowing edge trigger strip for screen-edge auto-hide docking
class EdgeDockHandle : public QWidget {
    Q_OBJECT
public:
    explicit EdgeDockHandle(QWidget *parent = nullptr);

    void setPalette(const ThemePalette &palette);
    void updateGeometryForSide(EdgeDockSide side);

signals:
    void triggered();

protected:
    void paintEvent(QPaintEvent *e) override;
    void enterEvent(QEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;

private:
    ThemePalette m_palette;
    EdgeDockSide m_side = EdgeDockSide::Right;
    bool m_hovered = false;
};

} // namespace qclip
