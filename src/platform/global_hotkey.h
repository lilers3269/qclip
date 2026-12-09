#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QString>

namespace qclip {

class GlobalHotkey : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    explicit GlobalHotkey(QObject *parent = nullptr);
    ~GlobalHotkey() override;

    bool registerHotkey(const QString &shortcut);
    void unregisterHotkey();
    QString currentHotkey() const;

    bool nativeEventFilter(const QByteArray &eventType, void *message, long *result) override;

signals:
    void activated();

private:
    bool m_registered = false;
    QString m_shortcut;
    unsigned int m_keycode = 0;
    unsigned int m_modifiers = 0;
};

} // namespace qclip
