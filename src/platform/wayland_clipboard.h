#pragma once

#include <QByteArray>
#include <QHash>
#include <QMetaType>
#include <QMutex>
#include <QString>
#include <QThread>

#include <atomic>

namespace qclip {

struct CapturedClipboardData {
    QHash<QString, QByteArray> mimeData;
};

class WaylandClipboardWatcher : public QThread {
    Q_OBJECT
public:
    explicit WaylandClipboardWatcher(QObject *parent = nullptr);
    ~WaylandClipboardWatcher() override;

    bool isActive() const { return m_active.load(); }
    void setSelection(const QHash<QString, QByteArray> &mimeData);
    void stopWatcher();

signals:
    void clipboardChanged(const qclip::CapturedClipboardData &data);
    void ready(bool supported);

protected:
    void run() override;

private:
    void wakeLoop();

    std::atomic<bool> m_running{false};
    std::atomic<bool> m_active{false};
    int m_wakePipe[2] = {-1, -1};

    QMutex m_pendingMutex;
    bool m_hasPendingSelection = false;
    QHash<QString, QByteArray> m_pendingSelection;
};

} // namespace qclip

Q_DECLARE_METATYPE(qclip::CapturedClipboardData)
