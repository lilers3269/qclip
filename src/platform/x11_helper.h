#pragma once

#include <QString>
#include <QtGlobal>

namespace qclip {

class X11Helper {
public:
    static bool isX11();
    static quint64 activeWindowId();
    static QString windowAppClass(quint64 winId);
    static void activateWindow(quint64 winId);
    static bool isTerminalApp(const QString &appClass);
    static bool sendPasteShortcut(bool useShift);
};

} // namespace qclip
