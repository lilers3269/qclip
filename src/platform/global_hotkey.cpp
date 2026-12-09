#include "platform/global_hotkey.h"
#include "platform/x11_helper.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QStringList>
#include <QX11Info>

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <xcb/xcb.h>

namespace qclip {

namespace {

const char *kDdeService = "com.deepin.daemon.Keybinding";
const char *kDdePath = "/com/deepin/daemon/Keybinding";
const char *kDdeIface = "com.deepin.daemon.Keybinding";
const char *kDdeShortcutName = "QClip";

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
    if (m_registered && !m_usingDde) {
        unregisterHotkey();
    }
    if (qApp) {
        qApp->removeNativeEventFilter(this);
    }
}

QString GlobalHotkey::currentHotkey() const
{
    return m_shortcut;
}

QString GlobalHotkey::backendName() const
{
    if (!m_registered) return QStringLiteral("none");
    return m_usingDde ? QStringLiteral("DDE-DBus") : QStringLiteral("X11");
}

QString GlobalHotkey::lastError() const
{
    return m_lastError;
}

QString GlobalHotkey::toDdeAccel(const QString &shortcut)
{
    const QStringList parts = shortcut.split('+', QString::SkipEmptyParts);
    if (parts.isEmpty()) return QString();

    QString accel;
    QString keyPart;
    for (const QString &raw : parts) {
        const QString p = raw.trimmed().toLower();
        if (p == "ctrl" || p == "control") {
            accel += "<Control>";
        } else if (p == "alt") {
            accel += "<Alt>";
        } else if (p == "shift") {
            accel += "<Shift>";
        } else if (p == "super" || p == "meta" || p == "win") {
            accel += "<Super>";
        } else {
            keyPart = raw.trimmed();
        }
    }

    if (keyPart.isEmpty()) return QString();

    const QString lower = keyPart.toLower();
    if (keyPart == "`" || lower == "grave") {
        accel += "grave";
    } else if (lower == "space") {
        accel += "space";
    } else if (lower.startsWith('f') && lower.size() <= 3) {
        accel += keyPart.toUpper();
    } else if (keyPart.size() == 1) {
        accel += keyPart.toLower();
    } else {
        accel += keyPart;
    }
    return accel;
}

void GlobalHotkey::removeDdeCustomShortcut()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface()->isServiceRegistered(kDdeService)) {
        return;
    }

    QDBusInterface iface(kDdeService, kDdePath, kDdeIface, bus);
    if (!iface.isValid()) return;

    auto deleteMatchingFromJson = [&iface](const QString &jsonStr) {
        const QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
        if (!doc.isArray()) return;
        const QJsonArray arr = doc.array();
        for (const QJsonValue &val : arr) {
            const QJsonObject obj = val.toObject();
            const QString name = obj.value("Name").toString();
            const QString id = obj.value("Id").toString();
            if (name == QLatin1String(kDdeShortcutName) && !id.isEmpty()) {
                iface.call("DeleteCustomShortcut", id);
            }
        }
    };

    // Custom shortcuts in dde-daemon are type 1; check both ListShortcutsByType(1) and ListAllShortcuts()
    QDBusReply<QString> customReply = iface.call("ListShortcutsByType", 1);
    if (customReply.isValid()) {
        deleteMatchingFromJson(customReply.value());
    }

    QDBusReply<QString> listReply = iface.call("ListAllShortcuts");
    if (listReply.isValid()) {
        deleteMatchingFromJson(listReply.value());
    }
}

bool GlobalHotkey::registerDdeHotkey(const QString &shortcut)
{
    m_lastError.clear();
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface()->isServiceRegistered(kDdeService)) {
        m_lastError = QStringLiteral("未检测到统信快捷键服务 (com.deepin.daemon.Keybinding)");
        qWarning() << "GlobalHotkey: DDE Keybinding service not available on session bus";
        return false;
    }

    const QString accel = toDdeAccel(shortcut);
    if (accel.isEmpty()) {
        m_lastError = QStringLiteral("无效的快捷键格式");
        qWarning() << "GlobalHotkey: invalid DDE accel from:" << shortcut;
        return false;
    }

    removeDdeCustomShortcut();

    QDBusInterface iface(kDdeService, kDdePath, kDdeIface, bus);
    if (!iface.isValid()) {
        m_lastError = iface.lastError().message();
        qWarning() << "GlobalHotkey: DDE Keybinding interface invalid:" << m_lastError;
        return false;
    }

    const QString execCmd = QCoreApplication::applicationFilePath() + " --toggle";
    QDBusMessage reply = iface.call("AddCustomShortcut", QString::fromLatin1(kDdeShortcutName), execCmd, accel);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        m_lastError = reply.errorMessage();
        qWarning() << "GlobalHotkey: DDE AddCustomShortcut failed for" << accel << ":" << m_lastError;
        return false;
    }

    m_registered = true;
    m_usingDde = true;
    m_shortcut = shortcut;
    qInfo() << "GlobalHotkey: registered DDE custom shortcut" << accel << "->" << execCmd;
    return true;
}

bool GlobalHotkey::registerX11Hotkey(const QString &shortcut)
{
    const QStringList parts = shortcut.split('+', QString::SkipEmptyParts);
    if (parts.isEmpty()) return false;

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

    if (keyPart.isEmpty()) return false;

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
        m_lastError = QStringLiteral("快捷键已被其他程序占用");
        qWarning() << "Hotkey already in use:" << shortcut;
        return false;
    }

    m_registered = true;
    m_usingDde = false;
    m_shortcut = shortcut;
    m_keycode = keycode;
    m_modifiers = mods;
    return true;
}

bool GlobalHotkey::registerHotkey(const QString &shortcut)
{
    unregisterHotkey();

    if (X11Helper::isX11()) {
        return registerX11Hotkey(shortcut);
    }
    return registerDdeHotkey(shortcut);
}

void GlobalHotkey::unregisterHotkey()
{
    if (!m_registered) return;

    if (m_usingDde) {
        removeDdeCustomShortcut();
    } else if (X11Helper::isX11()) {
        Display *dpy = QX11Info::display();
        Window root = DefaultRootWindow(dpy);
        const unsigned int lockMasks[4] = {0, Mod2Mask, LockMask, Mod2Mask | LockMask};
        for (unsigned int mask : lockMasks) {
            XUngrabKey(dpy, static_cast<int>(m_keycode), m_modifiers | mask, root);
        }
        XSync(dpy, False);
    }

    m_registered = false;
    m_usingDde = false;
    m_keycode = 0;
    m_modifiers = 0;
}

bool GlobalHotkey::nativeEventFilter(const QByteArray &eventType, void *message, long *result)
{
    Q_UNUSED(result);
    if (!m_registered || m_usingDde || eventType != "xcb_generic_event_t" || !message) {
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
