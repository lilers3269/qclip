#include "core/settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

namespace qclip {

namespace {

QStringList splitRuleList(const QString &raw)
{
    QString s = raw;
    s.replace(QStringLiteral("，"), ",");
    s.replace(';', ',');
    QStringList out;
    for (const QString &part : s.split(QRegularExpression("[,\\r\\n]+"), QString::SkipEmptyParts)) {
        const QString t = part.trimmed().toLower();
        if (!t.isEmpty() && !out.contains(t)) {
            out.append(t);
        }
    }
    return out;
}

} // namespace

Settings::Settings(QObject *parent)
    : QObject(parent)
{
    QSettings s("qclip", "qclip");
    m_hotkey = s.value("hotkey", "Alt+V").toString();
    m_popupMode = static_cast<PopupMode>(
        qBound(0, s.value("popupMode", static_cast<int>(PopupMode::Cursor)).toInt(), 2));

    m_edgeDockEnabled = s.value("edgeDockEnabled", false).toBool();
    m_edgeDockSide = static_cast<EdgeDockSide>(
        qBound(0, s.value("edgeDockSide", static_cast<int>(EdgeDockSide::Right)).toInt(), 2));
    m_edgeHideDelayMs = qBound(100, s.value("edgeHideDelayMs", 350).toInt(), 3000);

    if (s.contains("themePreset")) {
        m_themePreset = s.value("themePreset", "dusk_blue").toString();
    } else {
        const bool oldDark = s.value("darkTheme", true).toBool();
        m_themePreset = oldDark ? QStringLiteral("dusk_blue") : QStringLiteral("daylight");
    }
    m_windowOpacity = qBound(65, s.value("windowOpacity", 96).toInt(), 100);
    m_bgImagePath = s.value("backgroundImagePath", QString()).toString();
    m_bgImageOpacity = qBound(10, s.value("backgroundImageOpacity", 30).toInt(), 90);
    m_windowRadius = qBound(0, s.value("windowRadius", 14).toInt(), 20);
    m_fontSize = qBound(11, s.value("fontSize", 13).toInt(), 16);
    m_rowDensity = static_cast<RowDensity>(
        qBound(0, s.value("rowDensity", static_cast<int>(RowDensity::Comfortable)).toInt(), 2));
    m_animationsEnabled = s.value("animationsEnabled", true).toBool();
    m_hoverPreviewEnabled = s.value("hoverPreviewEnabled", true).toBool();

    m_leftClickAction = static_cast<MouseAction>(
        qBound(0, s.value("leftClickAction", static_cast<int>(MouseAction::Copy)).toInt(), 7));
    m_doubleClickAction = static_cast<MouseAction>(
        qBound(0, s.value("doubleClickAction", static_cast<int>(MouseAction::OpenDetail)).toInt(), 7));
    m_middleClickAction = static_cast<MouseAction>(
        qBound(0, s.value("middleClickAction", static_cast<int>(MouseAction::OpenDetail)).toInt(), 7));
    m_autoPaste = s.value("autoPaste", true).toBool();
    m_hideAfterCopy = s.value("hideAfterCopy", true).toBool();
    m_moveToTopOnCopy = s.value("moveToTopOnCopy", true).toBool();
    m_clearSearchOnShow = s.value("clearSearchOnShow", true).toBool();
    m_soundEnabled = s.value("soundEnabled", false).toBool();
    m_toastEnabled = s.value("toastEnabled", true).toBool();

    m_maxHistory = qBound(50, s.value("maxHistory", 500).toInt(), 5000);
    m_captureText = s.value("captureText", true).toBool();
    m_captureHtml = s.value("captureHtml", true).toBool();
    m_captureImages = s.value("captureImages", true).toBool();
    m_captureFiles = s.value("captureFiles", true).toBool();
    m_maxImageSizeMB = qBound(1, s.value("maxImageSizeMB", 20).toInt(), 100);
    m_appBlacklist = s.value("appBlacklist", "keepassxc,bitwarden,1password").toString();
    m_keywordBlacklist = s.value("keywordBlacklist", QString()).toString();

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

PopupMode Settings::popupMode() const { return m_popupMode; }
void Settings::setPopupMode(PopupMode mode)
{
    if (m_popupMode != mode) {
        m_popupMode = mode;
        sync();
        emit changed();
    }
}

bool Settings::edgeDockEnabled() const { return m_edgeDockEnabled; }
void Settings::setEdgeDockEnabled(bool enabled)
{
    if (m_edgeDockEnabled != enabled) {
        m_edgeDockEnabled = enabled;
        sync();
        emit changed();
    }
}

EdgeDockSide Settings::edgeDockSide() const { return m_edgeDockSide; }
void Settings::setEdgeDockSide(EdgeDockSide side)
{
    if (m_edgeDockSide != side) {
        m_edgeDockSide = side;
        sync();
        emit changed();
    }
}

int Settings::edgeHideDelayMs() const { return m_edgeHideDelayMs; }
void Settings::setEdgeHideDelayMs(int ms)
{
    const int clamped = qBound(100, ms, 3000);
    if (m_edgeHideDelayMs != clamped) {
        m_edgeHideDelayMs = clamped;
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

QString Settings::backgroundImagePath() const { return m_bgImagePath; }
void Settings::setBackgroundImagePath(const QString &path)
{
    if (m_bgImagePath != path) {
        m_bgImagePath = path;
        sync();
        emit changed();
    }
}

int Settings::backgroundImageOpacity() const { return m_bgImageOpacity; }
void Settings::setBackgroundImageOpacity(int percent)
{
    const int clamped = qBound(10, percent, 90);
    if (m_bgImageOpacity != clamped) {
        m_bgImageOpacity = clamped;
        sync();
        emit changed();
    }
}

int Settings::windowRadius() const { return m_windowRadius; }
void Settings::setWindowRadius(int px)
{
    const int clamped = qBound(0, px, 20);
    if (m_windowRadius != clamped) {
        m_windowRadius = clamped;
        sync();
        emit changed();
    }
}

int Settings::fontSize() const { return m_fontSize; }
void Settings::setFontSize(int px)
{
    const int clamped = qBound(11, px, 16);
    if (m_fontSize != clamped) {
        m_fontSize = clamped;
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

MouseAction Settings::leftClickAction() const { return m_leftClickAction; }
void Settings::setLeftClickAction(MouseAction act)
{
    if (m_leftClickAction != act) {
        m_leftClickAction = act;
        sync();
        emit changed();
    }
}

MouseAction Settings::doubleClickAction() const { return m_doubleClickAction; }
void Settings::setDoubleClickAction(MouseAction act)
{
    if (m_doubleClickAction != act) {
        m_doubleClickAction = act;
        sync();
        emit changed();
    }
}

MouseAction Settings::middleClickAction() const { return m_middleClickAction; }
void Settings::setMiddleClickAction(MouseAction act)
{
    if (m_middleClickAction != act) {
        m_middleClickAction = act;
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

bool Settings::moveToTopOnCopy() const { return m_moveToTopOnCopy; }
void Settings::setMoveToTopOnCopy(bool enabled)
{
    if (m_moveToTopOnCopy != enabled) {
        m_moveToTopOnCopy = enabled;
        sync();
        emit changed();
    }
}

bool Settings::clearSearchOnShow() const { return m_clearSearchOnShow; }
void Settings::setClearSearchOnShow(bool enabled)
{
    if (m_clearSearchOnShow != enabled) {
        m_clearSearchOnShow = enabled;
        sync();
        emit changed();
    }
}

bool Settings::soundEnabled() const { return m_soundEnabled; }
void Settings::setSoundEnabled(bool enabled)
{
    if (m_soundEnabled != enabled) {
        m_soundEnabled = enabled;
        sync();
        emit changed();
    }
}

bool Settings::toastEnabled() const { return m_toastEnabled; }
void Settings::setToastEnabled(bool enabled)
{
    if (m_toastEnabled != enabled) {
        m_toastEnabled = enabled;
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

bool Settings::captureText() const { return m_captureText; }
void Settings::setCaptureText(bool enabled)
{
    if (m_captureText != enabled) {
        m_captureText = enabled;
        sync();
        emit changed();
    }
}

bool Settings::captureHtml() const { return m_captureHtml; }
void Settings::setCaptureHtml(bool enabled)
{
    if (m_captureHtml != enabled) {
        m_captureHtml = enabled;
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

bool Settings::captureFiles() const { return m_captureFiles; }
void Settings::setCaptureFiles(bool enabled)
{
    if (m_captureFiles != enabled) {
        m_captureFiles = enabled;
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

QString Settings::appBlacklist() const { return m_appBlacklist; }
void Settings::setAppBlacklist(const QString &csv)
{
    if (m_appBlacklist != csv) {
        m_appBlacklist = csv;
        sync();
        emit changed();
    }
}
QStringList Settings::appBlacklistList() const { return splitRuleList(m_appBlacklist); }

QString Settings::keywordBlacklist() const { return m_keywordBlacklist; }
void Settings::setKeywordBlacklist(const QString &csv)
{
    if (m_keywordBlacklist != csv) {
        m_keywordBlacklist = csv;
        sync();
        emit changed();
    }
}
QStringList Settings::keywordBlacklistList() const { return splitRuleList(m_keywordBlacklist); }

QString Settings::autostartFilePath() const
{
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    if (configDir.isEmpty()) {
        configDir = QDir::homePath() + "/.config";
    }
    return configDir + "/autostart/qclip.desktop";
}

bool Settings::autostart() const { return QFileInfo::exists(autostartFilePath()); }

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
    s.setValue("popupMode", static_cast<int>(m_popupMode));
    s.setValue("edgeDockEnabled", m_edgeDockEnabled);
    s.setValue("edgeDockSide", static_cast<int>(m_edgeDockSide));
    s.setValue("edgeHideDelayMs", m_edgeHideDelayMs);
    s.setValue("themePreset", m_themePreset);
    s.setValue("darkTheme", darkTheme());
    s.setValue("windowOpacity", m_windowOpacity);
    s.setValue("backgroundImagePath", m_bgImagePath);
    s.setValue("backgroundImageOpacity", m_bgImageOpacity);
    s.setValue("windowRadius", m_windowRadius);
    s.setValue("fontSize", m_fontSize);
    s.setValue("rowDensity", static_cast<int>(m_rowDensity));
    s.setValue("animationsEnabled", m_animationsEnabled);
    s.setValue("hoverPreviewEnabled", m_hoverPreviewEnabled);
    s.setValue("leftClickAction", static_cast<int>(m_leftClickAction));
    s.setValue("doubleClickAction", static_cast<int>(m_doubleClickAction));
    s.setValue("middleClickAction", static_cast<int>(m_middleClickAction));
    s.setValue("autoPaste", m_autoPaste);
    s.setValue("hideAfterCopy", m_hideAfterCopy);
    s.setValue("moveToTopOnCopy", m_moveToTopOnCopy);
    s.setValue("clearSearchOnShow", m_clearSearchOnShow);
    s.setValue("soundEnabled", m_soundEnabled);
    s.setValue("toastEnabled", m_toastEnabled);
    s.setValue("maxHistory", m_maxHistory);
    s.setValue("captureText", m_captureText);
    s.setValue("captureHtml", m_captureHtml);
    s.setValue("captureImages", m_captureImages);
    s.setValue("captureFiles", m_captureFiles);
    s.setValue("maxImageSizeMB", m_maxImageSizeMB);
    s.setValue("appBlacklist", m_appBlacklist);
    s.setValue("keywordBlacklist", m_keywordBlacklist);
    s.sync();
}

} // namespace qclip
