#include "platform/x11_clipboard_watcher.h"

#include <QDebug>
#include <QSet>
#include <QStringList>

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xfixes.h>

#include <cstring>
#include <poll.h>

namespace qclip {

namespace {

constexpr qint64 kMaxX11Bytes = 32 * 1024 * 1024;

bool waitSelectionNotify(Display *dpy, Window win, Atom propAtom, XEvent &outEv, int timeoutMs)
{
    const int xfd = ConnectionNumber(dpy);
    struct pollfd pfd;
    pfd.fd = xfd;
    pfd.events = POLLIN;

    int remaining = timeoutMs;
    while (remaining > 0) {
        while (XPending(dpy) > 0) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == SelectionNotify && ev.xselection.requestor == win) {
                if (ev.xselection.property == None || ev.xselection.property == propAtom) {
                    outEv = ev;
                    return true;
                }
            }
        }
        const int slice = (remaining > 50) ? 50 : remaining;
        if (::poll(&pfd, 1, slice) <= 0) {
            remaining -= slice;
        } else {
            remaining -= 5;
        }
    }
    return false;
}

QByteArray readSelectionTarget(Display *dpy, Window win, Atom clipboardAtom, Atom targetAtom,
                               Atom propAtom, Atom incrAtom)
{
    XDeleteProperty(dpy, win, propAtom);
    XConvertSelection(dpy, clipboardAtom, targetAtom, propAtom, win, CurrentTime);
    XFlush(dpy);

    XEvent notify;
    if (!waitSelectionNotify(dpy, win, propAtom, notify, 600)) {
        return QByteArray();
    }
    if (notify.xselection.property == None) {
        return QByteArray();
    }

    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nItems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = nullptr;

    if (XGetWindowProperty(dpy, win, propAtom, 0, (~0L) / 4, True, AnyPropertyType,
                           &actualType, &actualFormat, &nItems, &bytesAfter, &data) != Success) {
        return QByteArray();
    }

    QByteArray result;
    if (actualType == incrAtom) {
        if (data) XFree(data);
        // Handle incremental transfer for large images/text
        const int xfd = ConnectionNumber(dpy);
        struct pollfd pfd;
        pfd.fd = xfd;
        pfd.events = POLLIN;
        int idleMs = 0;
        while (idleMs < 1500 && result.size() < kMaxX11Bytes) {
            if (XPending(dpy) == 0) {
                if (::poll(&pfd, 1, 50) <= 0) {
                    idleMs += 50;
                    continue;
                }
            }
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == PropertyNotify && ev.xproperty.window == win &&
                ev.xproperty.atom == propAtom && ev.xproperty.state == PropertyNewValue) {
                idleMs = 0;
                unsigned char *chunk = nullptr;
                unsigned long cnt = 0;
                unsigned long after = 0;
                Atom chunkType = None;
                int chunkFmt = 0;
                if (XGetWindowProperty(dpy, win, propAtom, 0, (~0L) / 4, True, AnyPropertyType,
                                       &chunkType, &chunkFmt, &cnt, &after, &chunk) == Success) {
                    if (cnt == 0) {
                        if (chunk) XFree(chunk);
                        break;
                    }
                    const int unitBytes = (chunkFmt == 32) ? static_cast<int>(sizeof(long)) : (chunkFmt / 8);
                    if (chunk && unitBytes > 0) {
                        result.append(reinterpret_cast<const char *>(chunk), static_cast<int>(cnt) * unitBytes);
                    }
                    if (chunk) XFree(chunk);
                }
            }
        }
        return result;
    }

    if (data && nItems > 0 && actualFormat > 0) {
        const int unitBytes = (actualFormat == 32) ? static_cast<int>(sizeof(long)) : (actualFormat / 8);
        result.append(reinterpret_cast<const char *>(data), static_cast<int>(nItems) * unitBytes);
    }
    if (data) XFree(data);
    return result;
}

} // namespace

X11ClipboardWatcher::X11ClipboardWatcher(QObject *parent)
    : QThread(parent)
{
}

X11ClipboardWatcher::~X11ClipboardWatcher()
{
    stopWatcher();
}

void X11ClipboardWatcher::stopWatcher()
{
    m_running.store(false);
    if (isRunning()) {
        wait(1500);
    }
}

void X11ClipboardWatcher::run()
{
    Display *dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        qWarning() << "X11ClipboardWatcher: failed to open X11/XWayland DISPLAY";
        return;
    }

    int xfixesEventBase = 0;
    int xfixesErrorBase = 0;
    if (!XFixesQueryExtension(dpy, &xfixesEventBase, &xfixesErrorBase)) {
        qWarning() << "X11ClipboardWatcher: XFixes extension unavailable";
        XCloseDisplay(dpy);
        return;
    }

    Window root = DefaultRootWindow(dpy);
    Window win = XCreateSimpleWindow(dpy, root, 0, 0, 1, 1, 0, 0, 0);
    XSelectInput(dpy, win, PropertyChangeMask);

    Atom clipboardAtom = XInternAtom(dpy, "CLIPBOARD", False);
    Atom targetsAtom = XInternAtom(dpy, "TARGETS", False);
    Atom propAtom = XInternAtom(dpy, "QCLIP_SELECTION_DATA", False);
    Atom incrAtom = XInternAtom(dpy, "INCR", False);
    Atom uriListAtom = XInternAtom(dpy, "text/uri-list", False);
    Atom pngAtom = XInternAtom(dpy, "image/png", False);
    Atom jpgAtom = XInternAtom(dpy, "image/jpeg", False);
    Atom bmpAtom = XInternAtom(dpy, "image/bmp", False);
    Atom utf8Atom = XInternAtom(dpy, "UTF8_STRING", False);
    Atom textUtf8Atom = XInternAtom(dpy, "text/plain;charset=utf-8", False);
    Atom htmlAtom = XInternAtom(dpy, "text/html", False);

    XFixesSelectSelectionInput(dpy, win, clipboardAtom, XFixesSetSelectionOwnerNotifyMask);
    XFlush(dpy);

    qInfo() << "X11ClipboardWatcher: watching CLIPBOARD via XFixes on DISPLAY";
    m_running.store(true);

    const int xfd = ConnectionNumber(dpy);
    struct pollfd pfd;
    pfd.fd = xfd;
    pfd.events = POLLIN;

    while (m_running.load()) {
        if (XPending(dpy) == 0) {
            if (::poll(&pfd, 1, 200) <= 0) {
                continue;
            }
        }

        bool ownerChanged = false;
        while (XPending(dpy) > 0) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == xfixesEventBase + XFixesSelectionNotify) {
                auto *sev = reinterpret_cast<XFixesSelectionNotifyEvent *>(&ev);
                if (sev->selection == clipboardAtom) {
                    ownerChanged = true;
                }
            }
        }

        if (!ownerChanged) continue;

        // Brief settle delay before requesting targets
        QThread::msleep(45);

        QByteArray targetsRaw = readSelectionTarget(dpy, win, clipboardAtom, targetsAtom, propAtom, incrAtom);
        QSet<Atom> offered;
        if (!targetsRaw.isEmpty()) {
            const int count = targetsRaw.size() / static_cast<int>(sizeof(Atom));
            const auto *atoms = reinterpret_cast<const Atom *>(targetsRaw.constData());
            for (int i = 0; i < count; ++i) {
                offered.insert(atoms[i]);
            }
        }

        CapturedClipboardData captured;
        if (offered.contains(uriListAtom)) {
            QByteArray raw = readSelectionTarget(dpy, win, clipboardAtom, uriListAtom, propAtom, incrAtom);
            if (!raw.isEmpty()) captured.mimeData.insert("text/uri-list", raw);
        }

        if (captured.mimeData.isEmpty()) {
            if (offered.contains(pngAtom)) {
                QByteArray raw = readSelectionTarget(dpy, win, clipboardAtom, pngAtom, propAtom, incrAtom);
                if (!raw.isEmpty()) captured.mimeData.insert("image/png", raw);
            } else if (offered.contains(jpgAtom)) {
                QByteArray raw = readSelectionTarget(dpy, win, clipboardAtom, jpgAtom, propAtom, incrAtom);
                if (!raw.isEmpty()) captured.mimeData.insert("image/jpeg", raw);
            } else if (offered.contains(bmpAtom)) {
                QByteArray raw = readSelectionTarget(dpy, win, clipboardAtom, bmpAtom, propAtom, incrAtom);
                if (!raw.isEmpty()) captured.mimeData.insert("image/bmp", raw);
            }
        }

        if (captured.mimeData.isEmpty()) {
            Atom txtTarget = offered.contains(textUtf8Atom) ? textUtf8Atom : utf8Atom;
            if (offered.isEmpty() || offered.contains(txtTarget) || offered.contains(XA_STRING)) {
                QByteArray raw = readSelectionTarget(dpy, win, clipboardAtom, txtTarget, propAtom, incrAtom);
                if (raw.isEmpty() && offered.contains(XA_STRING)) {
                    raw = readSelectionTarget(dpy, win, clipboardAtom, XA_STRING, propAtom, incrAtom);
                }
                if (!raw.isEmpty()) captured.mimeData.insert("text/plain", raw);
            }
            if (offered.contains(htmlAtom)) {
                QByteArray raw = readSelectionTarget(dpy, win, clipboardAtom, htmlAtom, propAtom, incrAtom);
                if (!raw.isEmpty() && raw.size() <= 256 * 1024) {
                    captured.mimeData.insert("text/html", raw);
                }
            }
        }

        if (!captured.mimeData.isEmpty()) {
            emit clipboardChanged(captured);
        }
    }

    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
}

} // namespace qclip
