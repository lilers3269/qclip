#include "platform/wayland_window_helper.h"
#include "platform/x11_helper.h"
#include "plasma-shell-client-protocol.h"

#include <QDebug>
#include <QGuiApplication>
#include <QHash>
#include <QWindow>
#include <qpa/qplatformnativeinterface.h>

#include <wayland-client.h>

#include <cstring>

namespace qclip {

namespace {

struct PlasmaEntry {
    wl_surface *wlSurf = nullptr;
    org_kde_plasma_surface *plasmaSurf = nullptr;
};

struct PlasmaState {
    bool initialized = false;
    wl_display *display = nullptr;
    wl_registry *registry = nullptr;
    org_kde_plasma_shell *shell = nullptr;
    QHash<QWidget *, PlasmaEntry> surfaces;
};

PlasmaState &plasmaState()
{
    static PlasmaState st;
    return st;
}

void onPlasmaGlobal(void *data, wl_registry *registry, uint32_t name,
                    const char *interface, uint32_t version)
{
    auto *st = static_cast<PlasmaState *>(data);
    if (std::strcmp(interface, org_kde_plasma_shell_interface.name) == 0 && !st->shell) {
        st->shell = static_cast<org_kde_plasma_shell *>(
            wl_registry_bind(registry, name, &org_kde_plasma_shell_interface, (version >= 1) ? 1 : version));
    }
}

void onPlasmaGlobalRemove(void *, wl_registry *, uint32_t) {}

const wl_registry_listener kPlasmaRegistryListener = {
    onPlasmaGlobal,
    onPlasmaGlobalRemove
};

void ensurePlasmaInit()
{
    PlasmaState &st = plasmaState();
    if (st.initialized) return;
    st.initialized = true;

    if (X11Helper::isX11()) return;
    QPlatformNativeInterface *pni = QGuiApplication::platformNativeInterface();
    if (!pni) return;

    st.display = static_cast<wl_display *>(pni->nativeResourceForIntegration("wl_display"));
    if (!st.display) return;

    st.registry = wl_display_get_registry(st.display);
    wl_registry_add_listener(st.registry, &kPlasmaRegistryListener, &st);
    wl_display_roundtrip(st.display);

    if (st.shell) {
        qInfo() << "WaylandWindowHelper: bound org_kde_plasma_shell successfully";
    } else {
        qInfo() << "WaylandWindowHelper: org_kde_plasma_shell not advertised by compositor";
    }
}

} // namespace

bool WaylandWindowHelper::isPlasmaShellAvailable()
{
    ensurePlasmaInit();
    return plasmaState().shell != nullptr;
}

void WaylandWindowHelper::releaseWidget(QWidget *w)
{
    if (!w) return;
    PlasmaState &st = plasmaState();
    auto it = st.surfaces.find(w);
    if (it != st.surfaces.end()) {
        if (it->plasmaSurf) {
            org_kde_plasma_surface_destroy(it->plasmaSurf);
        }
        st.surfaces.erase(it);
    }
}

void WaylandWindowHelper::moveWidget(QWidget *w, int x, int y, bool skipTaskbar, bool panelRole)
{
    if (!w) return;
    w->move(x, y);

    if (X11Helper::isX11()) {
        return;
    }

    ensurePlasmaInit();
    PlasmaState &st = plasmaState();
    if (!st.shell || !st.display) {
        return;
    }

    if (!w->windowHandle()) {
        w->winId();
    }
    QWindow *win = w->windowHandle();
    if (!win) return;

    QPlatformNativeInterface *pni = QGuiApplication::platformNativeInterface();
    if (!pni) return;

    auto *wlSurf = static_cast<wl_surface *>(pni->nativeResourceForWindow("surface", win));
    if (!wlSurf) return;

    PlasmaEntry &entry = st.surfaces[w];
    if (entry.wlSurf != wlSurf) {
        if (entry.plasmaSurf) {
            org_kde_plasma_surface_destroy(entry.plasmaSurf);
            entry.plasmaSurf = nullptr;
        }
        entry.wlSurf = wlSurf;
        entry.plasmaSurf = org_kde_plasma_shell_get_surface(st.shell, wlSurf);
        if (entry.plasmaSurf) {
            org_kde_plasma_surface_set_skip_taskbar(entry.plasmaSurf, skipTaskbar ? 1 : 0);
            if (panelRole) {
                org_kde_plasma_surface_set_role(entry.plasmaSurf, ORG_KDE_PLASMA_SURFACE_ROLE_ONSCREENDISPLAY);
            }
        }
    }

    if (entry.plasmaSurf) {
        org_kde_plasma_surface_set_position(entry.plasmaSurf, x, y);
        wl_display_flush(st.display);
    }
}

} // namespace qclip
