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

    if (s.contains("themePreset")) {
        m_themePreset = s.value("themePreset", "dusk_blue").toString();
    } else {
        const bool oldDark = s.value("darkTheme", true).toBool();
        m_themePreset = oldDark ? QStringLiteral("dusk_blue") : QStringLiteral("daylight");
    }

    m_windowOpacity = qBound(65, s.value("windowOpacity", 96).toInt(), 100);
    m_rowDensity = static_cast<RowDensity>(
        qBound(0, s.value("rowDensity", static_cast<int>(RowDensity::Comfortable)).toInt(), 2));
    m_animationsEnabled = s.value("animationsEnabled", true).toBool();
    m_hoverPreviewEnabled = s.value("hoverPreviewEnabled", true).toBool();
    m_autoPaste = s.value("autoPaste", true).toBool();
    m_hideAfterCopy = s.value("hideAfterCopy", true).toBool();
    m_maxHistory = qBound(50, s.value("maxHistory", 500).toInt(), 5000);
    m_captureImages = s.value("captureImages", true).toBool();
    m_maxImageSizeMB = qBound(1, s.value("maxImageSizeMB", 20).toInt(), 100);
    m_popupMode = static_cast<PopupMode>(
        qBound(0, s.value("popupMode", static_cast<int>(PopupMode::Cursor)).toInt(), 2));
    m_lastPos = s.value("lastWindowPos", QPoint(-1, -1)).toPoint();
    m_lastSize = s.value("lastWindowSize", QSize(410, 610)).toSize();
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

QString Settings::themePreset() const { return m_themePreset; }

void Settings::setThemePreset(const QString &preset)
{
    if (!preset.isEmpty() && m_themePreset != preset) {
        m_themePreset = preset;
        sync();
        emit changed();
    }
}

bool Settings::darkTheme() const
{
    return m_themePreset != QLatin1String("daylight") &&
           m_themePreset != QLatin1String("sakura");
}

void Settings::setDarkTheme(bool dark)
{
    setThemePreset(dark ? QStringLiteral("dusk_blue") : QStringLiteral("daylight"));
}

int Settings::windowOpacity() const { return m_windowOpacity; }

void Settings::setWindowOpacity(int percent)
{
    const int clamped = qBound(65, percent, 100);
    if (m_windowOpacity != clamped) {
        m_windowOpacity = clamped;
        sync();
        emit changed();
    }
}

RowDensity Settings::rowDensity() const { return m_rowDensity; }

void Settings::setRowDensity(RowDensity density)
{
    if (m_rowDensity != density) {
        m_rowDensity = density;
        sync();
        emit changed();
    }
}

bool Settings::animationsEnabled() const { return m_animationsEnabled; }

void Settings::setAnimationsEnabled(bool enabled)
{
    if (m_animationsEnabled != enabled) {
        m_animationsEnabled = enabled;
        sync();
        emit changed();
    }
}

bool Settings::hoverPreviewEnabled() const { return m_hoverPreviewEnabled; }

void Settings::setHoverPreviewEnabled(bool enabled)
{
    if (m_hoverPreviewEnabled != enabled) {
        m_hoverPreviewEnabled = enabled;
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

bool Settings::hideAfterCopy() const { return m_hideAfterCopy; }

void Settings::setHideAfterCopy(bool enabled)
{
    if (m_hideAfterCopy != enabled) {
        m_hideAfterCopy = enabled;
        sync();
        emit changed();
    }
}

int Settings::maxHistory() const { return m_maxHistory; }

void Settings::setMaxHistory(int count)
{
    const int clamped = qBound(50, count, 5000);
    if (m_maxHistory != clamped) {
        m_maxHistory = clamped;
        sync();
        emit changed();
    }
}

bool Settings::captureImages() const { return m_captureImages; }

void Settings::setCaptureImages(bool enabled)
{
    if (m_captureImages != enabled) {
        m_captureImages = enabled;
        sync();
        emit changed();
    }
}

int Settings::maxImageSizeMB() const { return m_maxImageSizeMB; }

void Settings::setMaxImageSizeMB(int mb)
{
    const int clamped = qBound(1, mb, 100);
    if (m_maxImageSizeMB != clamped) {
        m_maxImageSizeMB = clamped;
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
    const QString path = autostartFilePath();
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
    s.setValue("themePreset", m_themePreset);
    s.setValue("darkTheme", darkTheme());
    s.setValue("windowOpacity", m_windowOpacity);
    s.setValue("rowDensity", static_cast<int>(m_rowDensity));
    s.setValue("animationsEnabled", m_animationsEnabled);
    s.setValue("hoverPreviewEnabled", m_hoverPreviewEnabled);
    s.setValue("autoPaste", m_autoPaste);
    s.setValue("hideAfterCopy", m_hideAfterCopy);
    s.setValue("maxHistory", m_maxHistory);
    s.setValue("captureImages", m_captureImages);
    s.setValue("maxImageSizeMB", m_maxImageSizeMB);
    s.setValue("popupMode", static_cast<int>(m_popupMode));
    s.sync();
}

} // namespace qclip
