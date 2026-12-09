#include "platform/wayland_window_helper.h"
#include "platform/x11_helper.h"

#include <QWindow>

namespace qclip {

bool WaylandWindowHelper::isPlasmaShellAvailable()
{
    // On UOS 20 (dde-kwin / dwayland), Qt's platform plugin already attaches
    // org_kde_plasma_shell_surface internally and forwards QWindow::setPosition().
    return true;
}

void WaylandWindowHelper::releaseWidget(QWidget *w)
{
    Q_UNUSED(w);
}

void WaylandWindowHelper::moveWidget(QWidget *w, int x, int y, bool skipTaskbar, bool panelRole)
{
    Q_UNUSED(skipTaskbar);
    Q_UNUSED(panelRole);
    if (!w) return;

    w->move(x, y);
    if (QWindow *win = w->windowHandle()) {
        win->setPosition(x, y);
    }
}

} // namespace qclip
