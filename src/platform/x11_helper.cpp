#include "platform/x11_helper.h"

#include <QSet>
#include <QX11Info>

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>

#include <cstring>

namespace qclip {

namespace {

int silentXErrorHandler(Display *, XErrorEvent *)
{
    return 0;
}

} // namespace

bool X11Helper::isX11()
{
    return QX11Info::isPlatformX11() && QX11Info::display() != nullptr;
}

quint64 X11Helper::activeWindowId()
{
    if (!isX11()) return 0;
    Display *dpy = QX11Info::display();
    Window root = DefaultRootWindow(dpy);
    Atom atom = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", True);
    if (atom == None) return 0;

    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nItems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *prop = nullptr;

    auto prevHandler = XSetErrorHandler(silentXErrorHandler);
    int status = XGetWindowProperty(
        dpy, root, atom, 0, 1, False, XA_WINDOW,
        &actualType, &actualFormat, &nItems, &bytesAfter, &prop);
    XSetErrorHandler(prevHandler);

    quint64 result = 0;
    if (status == Success && prop != nullptr) {
        if (nItems >= 1) {
            Window win = *reinterpret_cast<Window *>(prop);
            result = static_cast<quint64>(win);
        }
        XFree(prop);
    }
    return result;
}

QString X11Helper::windowAppClass(quint64 winId)
{
    if (!isX11() || winId == 0) return QString();
    Display *dpy = QX11Info::display();

    XClassHint hint;
    hint.res_name = nullptr;
    hint.res_class = nullptr;

    auto prevHandler = XSetErrorHandler(silentXErrorHandler);
    Status ok = XGetClassHint(dpy, static_cast<Window>(winId), &hint);
    XSync(dpy, False);
    XSetErrorHandler(prevHandler);

    QString result;
    if (ok) {
        if (hint.res_class && hint.res_class[0] != '\0') {
            result = QString::fromUtf8(hint.res_class).toLower();
        } else if (hint.res_name && hint.res_name[0] != '\0') {
            result = QString::fromUtf8(hint.res_name).toLower();
        }
        if (hint.res_name) XFree(hint.res_name);
        if (hint.res_class) XFree(hint.res_class);
    }
    return result;
}

void X11Helper::activateWindow(quint64 winId)
{
    if (!isX11() || winId == 0) return;
    Display *dpy = QX11Info::display();
    Window root = DefaultRootWindow(dpy);
    Atom atom = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);

    XEvent ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.xclient.type = ClientMessage;
    ev.xclient.window = static_cast<Window>(winId);
    ev.xclient.message_type = atom;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = 2; // source indication: pager/utility
    ev.xclient.data.l[1] = CurrentTime;
    ev.xclient.data.l[2] = 0;

    auto prevHandler = XSetErrorHandler(silentXErrorHandler);
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XSync(dpy, False);
    XSetErrorHandler(prevHandler);
}

bool X11Helper::isTerminalApp(const QString &appClass)
{
    static const QSet<QString> terminals = {
        "deepin-terminal",
        "gnome-terminal",
        "gnome-terminal-server",
        "konsole",
        "xterm",
        "uxterm",
        "alacritty",
        "kitty",
        "terminator",
        "tilix",
        "xfce4-terminal",
        "mate-terminal",
        "lxterminal",
        "qterminal",
        "urxvt",
        "rxvt",
        "st",
        "wezterm",
        "org.wezfurlong.wezterm"
    };
    const QString lower = appClass.trimmed().toLower();
    if (terminals.contains(lower)) {
        return true;
    }
    return lower.contains("terminal") || lower.contains("konsole");
}

bool X11Helper::sendPasteShortcut(bool useShift)
{
    if (!isX11()) return false;
    Display *dpy = QX11Info::display();

    int eventBase = 0, errorBase = 0, major = 0, minor = 0;
    if (!XTestQueryExtension(dpy, &eventBase, &errorBase, &major, &minor)) {
        return false;
    }

    const KeyCode ctrlCode = XKeysymToKeycode(dpy, XK_Control_L);
    const KeyCode shiftCode = XKeysymToKeycode(dpy, XK_Shift_L);
    const KeyCode vCode = XKeysymToKeycode(dpy, XK_v);
    if (ctrlCode == 0 || vCode == 0) {
        return false;
    }

    auto prevHandler = XSetErrorHandler(silentXErrorHandler);

    // Ensure Alt/Super are released if user triggered via hotkey
    const KeyCode altL = XKeysymToKeycode(dpy, XK_Alt_L);
    const KeyCode altR = XKeysymToKeycode(dpy, XK_Alt_R);
    if (altL) XTestFakeKeyEvent(dpy, altL, False, CurrentTime);
    if (altR) XTestFakeKeyEvent(dpy, altR, False, CurrentTime);

    XTestFakeKeyEvent(dpy, ctrlCode, True, CurrentTime);
    if (useShift && shiftCode != 0) {
        XTestFakeKeyEvent(dpy, shiftCode, True, CurrentTime);
    }
    XTestFakeKeyEvent(dpy, vCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, vCode, False, CurrentTime);
    if (useShift && shiftCode != 0) {
        XTestFakeKeyEvent(dpy, shiftCode, False, CurrentTime);
    }
    XTestFakeKeyEvent(dpy, ctrlCode, False, CurrentTime);

    XSync(dpy, False);
    XSetErrorHandler(prevHandler);
    return true;
}

} // namespace qclip
