#pragma once

#include <QWidget>

namespace qclip {

class WaylandWindowHelper {
public:
    static bool isPlasmaShellAvailable();
    static void moveWidget(QWidget *w, int x, int y, bool skipTaskbar = true, bool panelRole = false);
    static void releaseWidget(QWidget *w);
};

} // namespace qclip
