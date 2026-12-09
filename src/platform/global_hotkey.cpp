#include "platform/global_hotkey.h"
#include "platform/x11_helper.h"

#include <QCoreApplication>
#include <QDebug>
#include <QStringList>
#include <QX11Info>

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <xcb/xcb.h>

namespace qclip {

namespace {

bool g_grabError = false;

int grabErrorHandler(Display *, XErrorEvent *ev)
{
    if (ev && (ev->error_code == BadAccess || ev->error_code == BadValue)) {
        g_grabError = true;
    }
    return 0;
}

KeySym parseKeySym(const QString &keyToken)
{
    const QString t = keyToken.trimmed();
    if (t.isEmpty()) return NoSymbol;

    if (t.size() == 1) {
        const QChar c = t.at(0);
        if (c == '`') return XK_grave;
        const QByteArray utf8 = t.toLower().toUtf8();
        return XStringToKeysym(utf8.constData());
    }

    const QString lower = t.toLower();
    if (lower == "space") return XK_space;
    if (lower == "tab") return XK_Tab;
    if (lower == "grave" || lower == "tilde") return XK_grave;
    if (lower == "insert" || lower == "ins") return XK_Insert;
    if (lower == "home") return XK_Home;
    if (lower == "end") return XK_End;
    if (lower == "return" || lower == "enter") return XK_Return;

    // Function keys F1-F12
    if (lower.startsWith('f') && lower.size() <= 3) {
        bool ok = false;
        int n = lower.mid(1).toInt(&ok);
        if (ok && n >= 1 && n <= 12) {
            return XK_F1 + static_cast<KeySym>(n - 1);
        }
    }

    const QByteArray raw = t.toUtf8();
    return XStringToKeysym(raw.constData());
}

} // namespace

GlobalHotkey::GlobalHotkey(QObject *parent)
    : QObject(parent)
{
    if (qApp) {
        qApp->installNativeEventFilter(this);
    }
}

GlobalHotkey::~GlobalHotkey()
{
    unregisterHotkey();
    if (qApp) {
        qApp->removeNativeEventFilter(this);
    }
}

QString GlobalHotkey::currentHotkey() const
{
    return m_shortcut;
}

bool GlobalHotkey::registerHotkey(const QString &shortcut)
{
    unregisterHotkey();

    if (!X11Helper::isX11()) {
        qWarning() << "GlobalHotkey requires X11.";
        return false;
    }

    const QStringList parts = shortcut.split('+', QString::SkipEmptyParts);
    if (parts.isEmpty()) {
        return false;
    }

    unsigned int mods = 0;
    QString keyPart;
    for (const QString &raw : parts) {
        const QString p = raw.trimmed().toLower();
        if (p == "ctrl" || p == "control") {
            mods |= ControlMask;
        } else if (p == "alt") {
            mods |= Mod1Mask;
        } else if (p == "shift") {
            mods |= ShiftMask;
        } else if (p == "super" || p == "meta" || p == "win") {
            mods |= Mod4Mask;
        } else {
            keyPart = raw.trimmed();
        }
    }

    if (keyPart.isEmpty()) {
        return false;
    }

    Display *dpy = QX11Info::display();
    KeySym sym = parseKeySym(keyPart);
    if (sym == NoSymbol) {
        qWarning() << "Unknown hotkey symbol:" << keyPart;
        return false;
    }

    KeyCode keycode = XKeysymToKeycode(dpy, sym);
    if (keycode == 0) {
        qWarning() << "Failed to resolve X11 keycode for:" << keyPart;
        return false;
    }

    Window root = DefaultRootWindow(dpy);
    const unsigned int lockMasks[4] = {0, Mod2Mask, LockMask, Mod2Mask | LockMask};

    g_grabError = false;
    auto prevHandler = XSetErrorHandler(grabErrorHandler);
    for (unsigned int mask : lockMasks) {
        XGrabKey(dpy, keycode, mods | mask, root, True, GrabModeAsync, GrabModeAsync);
    }
    XSync(dpy, False);
    XSetErrorHandler(prevHandler);

    if (g_grabError) {
        for (unsigned int mask : lockMasks) {
            XUngrabKey(dpy, keycode, mods | mask, root);
        }
        XSync(dpy, False);
        qWarning() << "Hotkey already in use:" << shortcut;
        return false;
    }

    m_registered = true;
    m_shortcut = shortcut;
    m_keycode = keycode;
    m_modifiers = mods;
    return true;
}

void GlobalHotkey::unregisterHotkey()
{
    if (!m_registered || !X11Helper::isX11()) {
        m_registered = false;
        return;
    }

    Display *dpy = QX11Info::display();
    Window root = DefaultRootWindow(dpy);
    const unsigned int lockMasks[4] = {0, Mod2Mask, LockMask, Mod2Mask | LockMask};
    for (unsigned int mask : lockMasks) {
        XUngrabKey(dpy, static_cast<int>(m_keycode), m_modifiers | mask, root);
    }
    XSync(dpy, False);

    m_registered = false;
    m_keycode = 0;
    m_modifiers = 0;
}

bool GlobalHotkey::nativeEventFilter(const QByteArray &eventType, void *message, long *result)
{
    Q_UNUSED(result);
    if (!m_registered || eventType != "xcb_generic_event_t" || !message) {
        return false;
    }

    auto *ev = static_cast<xcb_generic_event_t *>(message);
    if ((ev->response_type & ~0x80) == XCB_KEY_PRESS) {
        auto *keyEv = reinterpret_cast<xcb_key_press_event_t *>(ev);
        const unsigned int cleanMask = ShiftMask | ControlMask | Mod1Mask | Mod4Mask;
        if (keyEv->detail == m_keycode && (keyEv->state & cleanMask) == m_modifiers) {
            emit activated();
            return true;
        }
    }
    return false;
}

} // namespace qclip
