#pragma once

#include "platform/wayland_clipboard.h"

#include <QThread>
#include <atomic>

namespace qclip {

// Direct Xlib + XFixes CLIPBOARD watcher (works on X11 and XWayland DISPLAY=:1)
class X11ClipboardWatcher : public QThread {
    Q_OBJECT
public:
    explicit X11ClipboardWatcher(QObject *parent = nullptr);
    ~X11ClipboardWatcher() override;

    void stopWatcher();

signals:
    void clipboardChanged(const qclip::CapturedClipboardData &data);

protected:
    void run() override;

private:
    std::atomic<bool> m_running{false};
};

} // namespace qclip
