#include "core/settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

namespace qclip {

Settings::Settings(QObject *parent)
    : QObject(parent)
{
    QSettings s("qclip", "qclip");
    m_hotkey = s.value("hotkey", "Alt+V").toString();
    m_darkTheme = s.value("darkTheme", true).toBool();
    m_autoPaste = s.value("autoPaste", true).toBool();
    m_maxHistory = qBound(50, s.value("maxHistory", 500).toInt(), 5000);
    m_popupMode = static_cast<PopupMode>(
        qBound(0, s.value("popupMode", static_cast<int>(PopupMode::Cursor)).toInt(), 2));
    m_lastPos = s.value("lastWindowPos", QPoint(-1, -1)).toPoint();
    m_lastSize = s.value("lastWindowSize", QSize(390, 580)).toSize();
}

QString Settings::hotkey() const { return m_hotkey; }

void Settings::setHotkey(const QString &hotkey)
{
    if (m_hotkey != hotkey && !hotkey.trimmed().isEmpty()) {
        m_hotkey = hotkey.trimmed();
        sync();
        emit changed();
    }
}

bool Settings::darkTheme() const { return m_darkTheme; }

void Settings::setDarkTheme(bool dark)
{
    if (m_darkTheme != dark) {
        m_darkTheme = dark;
        sync();
        emit changed();
    }
}

bool Settings::autoPaste() const { return m_autoPaste; }

void Settings::setAutoPaste(bool enabled)
{
    if (m_autoPaste != enabled) {
        m_autoPaste = enabled;
        sync();
        emit changed();
    }
}

int Settings::maxHistory() const { return m_maxHistory; }

void Settings::setMaxHistory(int count)
{
    int clamped = qBound(50, count, 5000);
    if (m_maxHistory != clamped) {
        m_maxHistory = clamped;
        sync();
        emit changed();
    }
}

PopupMode Settings::popupMode() const { return m_popupMode; }

void Settings::setPopupMode(PopupMode mode)
{
    if (m_popupMode != mode) {
        m_popupMode = mode;
        sync();
        emit changed();
    }
}

QString Settings::autostartFilePath() const
{
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    if (configDir.isEmpty()) {
        configDir = QDir::homePath() + "/.config";
    }
    return configDir + "/autostart/qclip.desktop";
}

bool Settings::autostart() const
{
    return QFileInfo::exists(autostartFilePath());
}

void Settings::setAutostart(bool enabled)
{
    QString path = autostartFilePath();
    if (!enabled) {
        QFile::remove(path);
        return;
    }

    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QTextStream out(&file);
        out.setCodec("UTF-8");
        const QString execPath = QCoreApplication::applicationFilePath();
        out << "[Desktop Entry]\n"
            << "Type=Application\n"
            << "Name=QClip\n"
            << "Comment=Lightweight Clipboard Manager for Linux\n"
            << "Exec=" << execPath << " --minimized\n"
            << "Icon=qclip\n"
            << "Terminal=false\n"
            << "Categories=Utility;\n"
            << "X-GNOME-Autostart-enabled=true\n";
        file.close();
    }
}

QPoint Settings::lastWindowPos() const { return m_lastPos; }

void Settings::setLastWindowPos(const QPoint &pos)
{
    m_lastPos = pos;
    QSettings s("qclip", "qclip");
    s.setValue("lastWindowPos", m_lastPos);
}

QSize Settings::lastWindowSize() const { return m_lastSize; }

void Settings::setLastWindowSize(const QSize &size)
{
    m_lastSize = size;
    QSettings s("qclip", "qclip");
    s.setValue("lastWindowSize", m_lastSize);
}

void Settings::sync()
{
    QSettings s("qclip", "qclip");
    s.setValue("hotkey", m_hotkey);
    s.setValue("darkTheme", m_darkTheme);
    s.setValue("autoPaste", m_autoPaste);
    s.setValue("maxHistory", m_maxHistory);
    s.setValue("popupMode", static_cast<int>(m_popupMode));
    s.sync();
}

} // namespace qclip
