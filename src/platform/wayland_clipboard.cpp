#include "platform/wayland_clipboard.h"
#include "wlr-data-control-unstable-v1-client-protocol.h"

#include <QDebug>
#include <QStringList>

#include <wayland-client.h>

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

namespace qclip {

namespace {

constexpr qint64 kMaxImageBytes = 32 * 1024 * 1024;
constexpr qint64 kMaxTextBytes = 2 * 1024 * 1024;
constexpr qint64 kMaxHtmlBytes = 256 * 1024;

struct OfferState {
    zwlr_data_control_offer_v1 *offer = nullptr;
    QStringList mimeTypes;
};

struct SourceState {
    zwlr_data_control_source_v1 *source = nullptr;
    QHash<QString, QByteArray> mimeData;
};

struct WlContext {
    WaylandClipboardWatcher *watcher = nullptr;
    wl_display *display = nullptr;
    wl_registry *registry = nullptr;
    wl_seat *seat = nullptr;
    zwlr_data_control_manager_v1 *manager = nullptr;
    zwlr_data_control_device_v1 *device = nullptr;

    OfferState *pendingOffer = nullptr;
    SourceState *activeSource = nullptr;
    bool ignoreOwnNextSelection = false;
};

QByteArray readOfferMime(wl_display *display, zwlr_data_control_offer_v1 *offer,
                         const QString &mime, qint64 maxBytes)
{
    int fds[2];
    if (::pipe(fds) != 0) {
        return QByteArray();
    }

    ::fcntl(fds[0], F_SETFL, O_NONBLOCK);
    const QByteArray mimeUtf8 = mime.toUtf8();
    zwlr_data_control_offer_v1_receive(offer, mimeUtf8.constData(), fds[1]);
    wl_display_flush(display);
    ::close(fds[1]);

    QByteArray out;
    char buf[8192];
    struct pollfd pfd;
    pfd.fd = fds[0];
    pfd.events = POLLIN;

    while (out.size() < maxBytes) {
        int ret = ::poll(&pfd, 1, 600);
        if (ret <= 0) {
            break;
        }
        ssize_t n = ::read(fds[0], buf, sizeof(buf));
        if (n > 0) {
            out.append(buf, static_cast<int>(n));
        } else if (n == 0) {
            break;
        } else if (errno != EAGAIN && errno != EINTR) {
            break;
        }
    }

    ::close(fds[0]);
    return out;
}

void onOfferMime(void *data, zwlr_data_control_offer_v1 *, const char *mimeType)
{
    auto *st = static_cast<OfferState *>(data);
    if (st && mimeType) {
        st->mimeTypes.append(QString::fromUtf8(mimeType));
    }
}

const zwlr_data_control_offer_v1_listener kOfferListener = {
    onOfferMime
};

void onSourceSend(void *data, zwlr_data_control_source_v1 *, const char *mimeType, int32_t fd)
{
    auto *st = static_cast<SourceState *>(data);
    if (st && mimeType) {
        const QString mime = QString::fromUtf8(mimeType);
        auto it = st->mimeData.constFind(mime);
        if (it != st->mimeData.constEnd()) {
            const QByteArray &payload = it.value();
            const char *ptr = payload.constData();
            ssize_t remaining = payload.size();
            while (remaining > 0) {
                ssize_t written = ::write(fd, ptr, static_cast<size_t>(remaining));
                if (written <= 0) {
                    if (errno == EINTR) continue;
                    break;
                }
                ptr += written;
                remaining -= written;
            }
        }
    }
    ::close(fd);
}

void onSourceCancelled(void *data, zwlr_data_control_source_v1 *source)
{
    auto *st = static_cast<SourceState *>(data);
    zwlr_data_control_source_v1_destroy(source);
    delete st;
}

const zwlr_data_control_source_v1_listener kSourceListener = {
    onSourceSend,
    onSourceCancelled
};

void onDeviceDataOffer(void *data, zwlr_data_control_device_v1 *, zwlr_data_control_offer_v1 *offer)
{
    auto *ctx = static_cast<WlContext *>(data);
    if (!offer) return;
    auto *st = new OfferState();
    st->offer = offer;
    zwlr_data_control_offer_v1_add_listener(offer, &kOfferListener, st);

    // Replace unconsumed pending offer if any
    if (ctx->pendingOffer) {
        zwlr_data_control_offer_v1_destroy(ctx->pendingOffer->offer);
        delete ctx->pendingOffer;
    }
    ctx->pendingOffer = st;
}

void onDeviceSelection(void *data, zwlr_data_control_device_v1 *, zwlr_data_control_offer_v1 *offer)
{
    auto *ctx = static_cast<WlContext *>(data);
    OfferState *st = ctx->pendingOffer;
    ctx->pendingOffer = nullptr;

    if (!offer) {
        if (st) {
            zwlr_data_control_offer_v1_destroy(st->offer);
            delete st;
        }
        return;
    }

    if (!st || st->offer != offer) {
        if (st) {
            zwlr_data_control_offer_v1_destroy(st->offer);
            delete st;
        }
        zwlr_data_control_offer_v1_destroy(offer);
        return;
    }

    if (ctx->ignoreOwnNextSelection) {
        ctx->ignoreOwnNextSelection = false;
        zwlr_data_control_offer_v1_destroy(st->offer);
        delete st;
        return;
    }

    CapturedClipboardData captured;
    const QStringList &mimes = st->mimeTypes;

    if (mimes.contains("text/uri-list")) {
        QByteArray raw = readOfferMime(ctx->display, offer, "text/uri-list", kMaxTextBytes);
        if (!raw.isEmpty()) {
            captured.mimeData.insert("text/uri-list", raw);
        }
    }

    if (captured.mimeData.isEmpty()) {
        const QStringList imgMimes = {"image/png", "image/jpeg", "image/bmp", "image/webp"};
        for (const QString &im : imgMimes) {
            if (mimes.contains(im)) {
                QByteArray raw = readOfferMime(ctx->display, offer, im, kMaxImageBytes);
                if (!raw.isEmpty()) {
                    captured.mimeData.insert(im, raw);
                    break;
                }
            }
        }
    }

    if (captured.mimeData.isEmpty()) {
        QString textMime;
        if (mimes.contains("text/plain;charset=utf-8")) {
            textMime = "text/plain;charset=utf-8";
        } else if (mimes.contains("UTF8_STRING")) {
            textMime = "UTF8_STRING";
        } else if (mimes.contains("text/plain")) {
            textMime = "text/plain";
        }
        if (!textMime.isEmpty()) {
            QByteArray raw = readOfferMime(ctx->display, offer, textMime, kMaxTextBytes);
            if (!raw.isEmpty()) {
                captured.mimeData.insert("text/plain", raw);
            }
        }
        if (mimes.contains("text/html")) {
            QByteArray raw = readOfferMime(ctx->display, offer, "text/html", kMaxHtmlBytes);
            if (!raw.isEmpty()) {
                captured.mimeData.insert("text/html", raw);
            }
        }
    }

    zwlr_data_control_offer_v1_destroy(st->offer);
    delete st;

    if (!captured.mimeData.isEmpty() && ctx->watcher) {
        emit ctx->watcher->clipboardChanged(captured);
    }
}

void onDeviceFinished(void *data, zwlr_data_control_device_v1 *device)
{
    auto *ctx = static_cast<WlContext *>(data);
    if (ctx && ctx->device == device) {
        ctx->device = nullptr;
    }
    zwlr_data_control_device_v1_destroy(device);
}

void onDevicePrimarySelection(void *, zwlr_data_control_device_v1 *, zwlr_data_control_offer_v1 *offer)
{
    if (offer) {
        zwlr_data_control_offer_v1_destroy(offer);
    }
}

const zwlr_data_control_device_v1_listener kDeviceListener = {
    onDeviceDataOffer,
    onDeviceSelection,
    onDeviceFinished,
    onDevicePrimarySelection
};

void onRegistryGlobal(void *data, wl_registry *registry, uint32_t name,
                      const char *interface, uint32_t version)
{
    auto *ctx = static_cast<WlContext *>(data);
    if (std::strcmp(interface, wl_seat_interface.name) == 0 && !ctx->seat) {
        ctx->seat = static_cast<wl_seat *>(
            wl_registry_bind(registry, name, &wl_seat_interface, 1));
    } else if (std::strcmp(interface, zwlr_data_control_manager_v1_interface.name) == 0 && !ctx->manager) {
        const uint32_t bindVer = (version >= 1) ? 1 : version;
        ctx->manager = static_cast<zwlr_data_control_manager_v1 *>(
            wl_registry_bind(registry, name, &zwlr_data_control_manager_v1_interface, bindVer));
    }
}

void onRegistryGlobalRemove(void *, wl_registry *, uint32_t) {}

const wl_registry_listener kRegistryListener = {
    onRegistryGlobal,
    onRegistryGlobalRemove
};

} // namespace

WaylandClipboardWatcher::WaylandClipboardWatcher(QObject *parent)
    : QThread(parent)
{
    if (::pipe(m_wakePipe) == 0) {
        ::fcntl(m_wakePipe[0], F_SETFL, O_NONBLOCK);
        ::fcntl(m_wakePipe[1], F_SETFL, O_NONBLOCK);
    }
}

WaylandClipboardWatcher::~WaylandClipboardWatcher()
{
    stopWatcher();
    if (m_wakePipe[0] >= 0) ::close(m_wakePipe[0]);
    if (m_wakePipe[1] >= 0) ::close(m_wakePipe[1]);
}

void WaylandClipboardWatcher::wakeLoop()
{
    if (m_wakePipe[1] >= 0) {
        char c = 'w';
        ssize_t ignored = ::write(m_wakePipe[1], &c, 1);
        Q_UNUSED(ignored);
    }
}

void WaylandClipboardWatcher::stopWatcher()
{
    m_running.store(false);
    wakeLoop();
    if (isRunning()) {
        wait(1500);
    }
}

void WaylandClipboardWatcher::setSelection(const QHash<QString, QByteArray> &mimeData)
{
    if (!m_active.load()) return;
    {
        QMutexLocker lock(&m_pendingMutex);
        m_pendingSelection = mimeData;
        m_hasPendingSelection = true;
    }
    wakeLoop();
}

void WaylandClipboardWatcher::run()
{
    WlContext ctx;
    ctx.watcher = this;
    ctx.display = wl_display_connect(nullptr);
    if (!ctx.display) {
        qWarning() << "WaylandClipboardWatcher: failed to connect to Wayland display";
        emit ready(false);
        return;
    }

    ctx.registry = wl_display_get_registry(ctx.display);
    wl_registry_add_listener(ctx.registry, &kRegistryListener, &ctx);
    wl_display_roundtrip(ctx.display);

    if (!ctx.manager || !ctx.seat) {
        qWarning() << "WaylandClipboardWatcher: compositor does not advertise zwlr_data_control_manager_v1";
        if (ctx.seat) wl_seat_destroy(ctx.seat);
        if (ctx.manager) zwlr_data_control_manager_v1_destroy(ctx.manager);
        wl_registry_destroy(ctx.registry);
        wl_display_disconnect(ctx.display);
        emit ready(false);
        return;
    }

    ctx.device = zwlr_data_control_manager_v1_get_data_device(ctx.manager, ctx.seat);
    zwlr_data_control_device_v1_add_listener(ctx.device, &kDeviceListener, &ctx);
    wl_display_roundtrip(ctx.display);

    m_running.store(true);
    m_active.store(true);
    qInfo() << "WaylandClipboardWatcher: bound zwlr_data_control_manager_v1 successfully";
    emit ready(true);

    const int wlFd = wl_display_get_fd(ctx.display);
    struct pollfd pfds[2];
    pfds[0].fd = wlFd;
    pfds[0].events = POLLIN;
    pfds[1].fd = m_wakePipe[0];
    pfds[1].events = POLLIN;

    while (m_running.load()) {
        // Apply pending set_selection request on Wayland thread
        QHash<QString, QByteArray> toSet;
        bool shouldSet = false;
        {
            QMutexLocker lock(&m_pendingMutex);
            if (m_hasPendingSelection) {
                toSet = m_pendingSelection;
                m_pendingSelection.clear();
                m_hasPendingSelection = false;
                shouldSet = true;
            }
        }
        if (shouldSet && ctx.device && ctx.manager) {
            auto *srcState = new SourceState();
            srcState->mimeData = toSet;
            srcState->source = zwlr_data_control_manager_v1_create_data_source(ctx.manager);
            zwlr_data_control_source_v1_add_listener(srcState->source, &kSourceListener, srcState);
            for (auto it = toSet.constBegin(); it != toSet.constEnd(); ++it) {
                const QByteArray m = it.key().toUtf8();
                zwlr_data_control_source_v1_offer(srcState->source, m.constData());
            }
            ctx.ignoreOwnNextSelection = true;
            zwlr_data_control_device_v1_set_selection(ctx.device, srcState->source);
            wl_display_flush(ctx.display);
        }

        while (wl_display_prepare_read(ctx.display) != 0) {
            if (wl_display_dispatch_pending(ctx.display) < 0) {
                m_running.store(false);
                break;
            }
        }
        if (!m_running.load()) break;

        if (wl_display_flush(ctx.display) < 0 && errno != EAGAIN) {
            wl_display_cancel_read(ctx.display);
            break;
        }

        int ret = ::poll(pfds, 2, 250);
        if (ret > 0 && (pfds[0].revents & POLLIN)) {
            if (wl_display_read_events(ctx.display) < 0) {
                break;
            }
            if (wl_display_dispatch_pending(ctx.display) < 0) {
                break;
            }
        } else {
            wl_display_cancel_read(ctx.display);
        }

        if (ret > 0 && (pfds[1].revents & POLLIN)) {
            char drain[64];
            while (::read(m_wakePipe[0], drain, sizeof(drain)) > 0) {}
        }
    }

    m_active.store(false);
    if (ctx.pendingOffer) {
        zwlr_data_control_offer_v1_destroy(ctx.pendingOffer->offer);
        delete ctx.pendingOffer;
    }
    if (ctx.device) zwlr_data_control_device_v1_destroy(ctx.device);
    if (ctx.manager) zwlr_data_control_manager_v1_destroy(ctx.manager);
    if (ctx.seat) wl_seat_destroy(ctx.seat);
    wl_registry_destroy(ctx.registry);
    wl_display_disconnect(ctx.display);
}

} // namespace qclip
