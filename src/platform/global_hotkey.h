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
    QString backendName() const;
    QString lastError() const;

    bool nativeEventFilter(const QByteArray &eventType, void *message, long *result) override;

signals:
    void activated();

private:
    bool registerX11Hotkey(const QString &shortcut);
    bool registerDdeHotkey(const QString &shortcut);
    void removeDdeCustomShortcut();
    static QString toDdeAccel(const QString &shortcut);

    bool m_registered = false;
    bool m_usingDde = false;
    QString m_shortcut;
    QString m_lastError;
    unsigned int m_keycode = 0;
    unsigned int m_modifiers = 0;
};

} // namespace qclip
