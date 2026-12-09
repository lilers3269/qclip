#include "core/clipboard_manager.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/x11_clipboard_watcher.h"
#include "platform/x11_helper.h"

#include <QApplication>
#include <QBuffer>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QMimeData>
#include <QRegularExpression>
#include <QUrl>

namespace qclip {

ClipboardManager::ClipboardManager(Database *db, Settings *settings, QObject *parent)
    : QObject(parent)
    , m_db(db)
    , m_settings(settings)
{
    qRegisterMetaType<qclip::CapturedClipboardData>("qclip::CapturedClipboardData");
    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(60);
    connect(&m_debounceTimer, &QTimer::timeout, this, &ClipboardManager::processClipboard);
}

ClipboardManager::~ClipboardManager()
{
    if (m_waylandWatcher) {
        m_waylandWatcher->stopWatcher();
    }
    if (m_x11Watcher) {
        m_x11Watcher->stopWatcher();
    }
}

void ClipboardManager::start()
{
    QClipboard *cb = QApplication::clipboard();
    connect(cb, &QClipboard::dataChanged, this, &ClipboardManager::onClipboardDataChanged);

    if (!X11Helper::isX11()) {
        // Wayland session: use native zwlr_data_control_manager_v1 for background capture
        m_waylandWatcher = new WaylandClipboardWatcher(this);
        connect(m_waylandWatcher, &WaylandClipboardWatcher::clipboardChanged,
                this, &ClipboardManager::onBackgroundCaptured, Qt::QueuedConnection);
        connect(m_waylandWatcher, &WaylandClipboardWatcher::ready,
                this, &ClipboardManager::onWaylandWatcherReady, Qt::QueuedConnection);
        m_waylandWatcher->start();
    }
}

void ClipboardManager::onWaylandWatcherReady(bool supported)
{
    if (!supported) {
        qInfo() << "ClipboardManager: falling back to X11/XWayland XFixes watcher";
        if (!m_x11Watcher) {
            m_x11Watcher = new X11ClipboardWatcher(this);
            connect(m_x11Watcher, &X11ClipboardWatcher::clipboardChanged,
                    this, &ClipboardManager::onBackgroundCaptured, Qt::QueuedConnection);
            m_x11Watcher->start();
        }
    }
}

void ClipboardManager::syncCurrentClipboard()
{
    if (!m_paused) {
        processClipboard();
    }
}

void ClipboardManager::setPaused(bool paused)
{
    m_paused = paused;
}

bool ClipboardManager::isPaused() const
{
    return m_paused;
}

void ClipboardManager::onClipboardDataChanged()
{
    if (m_paused) return;
    m_debounceTimer.start();
}

QString ClipboardManager::sha256Hex(const QByteArray &data)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

ClipType ClipboardManager::detectTextType(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty() || trimmed.contains('\n')) {
        return ClipType::Text;
    }

    static const QRegularExpression colorRe("^#([0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$");
    if (colorRe.match(trimmed).hasMatch()) {
        return ClipType::Color;
    }

    static const QRegularExpression urlRe("^https?://\\S+$", QRegularExpression::CaseInsensitiveOption);
    if (urlRe.match(trimmed).hasMatch()) {
        return ClipType::Link;
    }

    return ClipType::Text;
}

void ClipboardManager::saveCapturedItem(ClipItem &item)
{
    if (item.contentHash.isEmpty()) return;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (item.contentHash == m_ignoreHash && now < m_ignoreUntilMs) {
        return;
    }

    if (m_db->upsertClip(item, m_settings->maxHistory())) {
        emit itemCaptured(item);
    }
}

void ClipboardManager::onBackgroundCaptured(const CapturedClipboardData &data)
{
    if (m_paused || data.mimeData.isEmpty()) return;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    ClipItem item;
    item.createdAt = now;
    item.updatedAt = now;

    // 1. File list (text/uri-list)
    if (data.mimeData.contains("text/uri-list")) {
        const QString raw = QString::fromUtf8(data.mimeData.value("text/uri-list"));
        const QStringList lines = raw.split(QRegularExpression("[\r\n]+"), QString::SkipEmptyParts);
        QStringList localPaths;
        for (const QString &line : lines) {
            if (line.startsWith('#')) continue;
            const QUrl url(line.trimmed());
            if (url.isLocalFile()) {
                localPaths.append(url.toLocalFile());
            }
        }
        if (!localPaths.isEmpty()) {
            item.type = ClipType::Files;
            item.text = localPaths.join('\n');
            item.byteSize = item.text.toUtf8().size();
            item.contentHash = sha256Hex(QByteArray("FILES:") + item.text.toUtf8());
            saveCapturedItem(item);
            return;
        }
    }

    // 2. Images
    const QStringList imgMimes = {"image/png", "image/jpeg", "image/bmp", "image/webp"};
    for (const QString &im : imgMimes) {
        if (!data.mimeData.contains(im)) continue;
        const QByteArray rawImg = data.mimeData.value(im);
        QImage img;
        if (img.loadFromData(rawImg)) {
            QByteArray pngBytes;
            if (im == "image/png") {
                pngBytes = rawImg;
            } else {
                QBuffer buf(&pngBytes);
                buf.open(QIODevice::WriteOnly);
                img.save(&buf, "PNG");
            }
            if (pngBytes.isEmpty()) return;

            const QString hash = sha256Hex(QByteArray("IMG:") + pngBytes);
            if (hash == m_ignoreHash && now < m_ignoreUntilMs) {
                return;
            }

            const QString imgFile = hash + ".png";
            const QString thumbFile = hash + "_thumb.png";
            const QString fullImgPath = m_db->imageFullPath(imgFile);
            const QString fullThumbPath = m_db->thumbFullPath(thumbFile);

            if (!QFileInfo::exists(fullImgPath)) {
                QFile f(fullImgPath);
                if (f.open(QIODevice::WriteOnly)) {
                    f.write(pngBytes);
                    f.close();
                }
            }
            if (!QFileInfo::exists(fullThumbPath)) {
                QImage thumb = img.scaled(QSize(180, 112), Qt::KeepAspectRatio, Qt::SmoothTransformation);
                thumb.save(fullThumbPath, "PNG");
            }

            item.type = ClipType::Image;
            item.imagePath = imgFile;
            item.thumbPath = thumbFile;
            item.imageWidth = img.width();
            item.imageHeight = img.height();
            item.byteSize = pngBytes.size();
            item.text = QStringLiteral("图片 %1×%2").arg(img.width()).arg(img.height());
            item.contentHash = hash;
            saveCapturedItem(item);
            return;
        }
    }

    // 3. Text / HTML
    if (data.mimeData.contains("text/plain")) {
        const QString text = QString::fromUtf8(data.mimeData.value("text/plain"));
        if (text.trimmed().isEmpty()) return;

        item.type = detectTextType(text);
        item.text = text;
        if (data.mimeData.contains("text/html")) {
            const QByteArray htmlRaw = data.mimeData.value("text/html");
            if (htmlRaw.size() <= 256 * 1024) {
                item.html = QString::fromUtf8(htmlRaw);
            }
        }
        item.byteSize = text.toUtf8().size();
        item.contentHash = sha256Hex(QByteArray("TEXT:") + text.toUtf8());
        saveCapturedItem(item);
    }
}

void ClipboardManager::processClipboard()
{
    if (m_paused) return;

    QClipboard *cb = QApplication::clipboard();
    const QMimeData *mime = cb->mimeData(QClipboard::Clipboard);
    if (!mime) return;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    ClipItem item;
    item.createdAt = now;
    item.updatedAt = now;

    if (X11Helper::isX11()) {
        const quint64 activeWin = X11Helper::activeWindowId();
        if (activeWin != 0) {
            item.sourceApp = X11Helper::windowAppClass(activeWin);
        }
    }

    // 1. Local file list (text/uri-list)
    if (mime->hasUrls()) {
        QStringList localPaths;
        for (const QUrl &url : mime->urls()) {
            if (url.isLocalFile()) {
                localPaths.append(url.toLocalFile());
            }
        }
        if (!localPaths.isEmpty()) {
            item.type = ClipType::Files;
            item.text = localPaths.join('\n');
            item.byteSize = item.text.toUtf8().size();
            item.contentHash = sha256Hex(QByteArray("FILES:") + item.text.toUtf8());
        }
    }

    // 2. Image
    if (item.contentHash.isEmpty() && mime->hasImage()) {
        const QImage img = qvariant_cast<QImage>(mime->imageData());
        if (!img.isNull()) {
            QByteArray pngBytes;
            QBuffer buf(&pngBytes);
            buf.open(QIODevice::WriteOnly);
            if (img.save(&buf, "PNG")) {
                const QString hash = sha256Hex(QByteArray("IMG:") + pngBytes);
                if (hash == m_ignoreHash && now < m_ignoreUntilMs) {
                    return;
                }

                const QString imgFile = hash + ".png";
                const QString thumbFile = hash + "_thumb.png";
                const QString fullImgPath = m_db->imageFullPath(imgFile);
                const QString fullThumbPath = m_db->thumbFullPath(thumbFile);

                if (!QFileInfo::exists(fullImgPath)) {
                    QFile f(fullImgPath);
                    if (f.open(QIODevice::WriteOnly)) {
                        f.write(pngBytes);
                        f.close();
                    }
                }
                if (!QFileInfo::exists(fullThumbPath)) {
                    QImage thumb = img.scaled(QSize(180, 112), Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    thumb.save(fullThumbPath, "PNG");
                }

                item.type = ClipType::Image;
                item.imagePath = imgFile;
                item.thumbPath = thumbFile;
                item.imageWidth = img.width();
                item.imageHeight = img.height();
                item.byteSize = pngBytes.size();
                item.text = QStringLiteral("图片 %1×%2").arg(img.width()).arg(img.height());
                item.contentHash = hash;
            }
        }
    }

    // 3. Text / HTML / Link / Color
    if (item.contentHash.isEmpty() && mime->hasText()) {
        const QString text = mime->text();
        if (text.trimmed().isEmpty()) {
            return;
        }
        item.type = detectTextType(text);
        item.text = text;
        if (mime->hasHtml()) {
            const QString html = mime->html();
            if (html.toUtf8().size() <= 256 * 1024) {
                item.html = html;
            }
        }
        item.byteSize = text.toUtf8().size();
        item.contentHash = sha256Hex(QByteArray("TEXT:") + text.toUtf8());
    }

    saveCapturedItem(item);
}

bool ClipboardManager::applyToClipboard(const ClipItem &item, bool plainTextOnly)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_ignoreHash = item.contentHash;
    m_ignoreUntilMs = now + 1500;

    QHash<QString, QByteArray> wlMime;
    auto *mime = new QMimeData();

    if (item.type == ClipType::Image && !plainTextOnly) {
        const QString path = m_db->imageFullPath(item.imagePath);
        QFile f(path);
        QByteArray pngBytes;
        if (f.open(QIODevice::ReadOnly)) {
            pngBytes = f.readAll();
            f.close();
        }
        QImage img;
        if (!img.loadFromData(pngBytes)) {
            delete mime;
            return false;
        }
        mime->setImageData(img);
        wlMime.insert("image/png", pngBytes);
    } else if (item.type == ClipType::Files && !plainTextOnly) {
        const QStringList paths = item.text.split('\n', QString::SkipEmptyParts);
        QList<QUrl> urls;
        QStringList uriLines;
        for (const QString &p : paths) {
            const QUrl u = QUrl::fromLocalFile(p);
            urls.append(u);
            uriLines.append(u.toString());
        }
        mime->setUrls(urls);
        mime->setText(item.text);

        const QByteArray uriBytes = (uriLines.join("\r\n") + "\r\n").toUtf8();
        const QByteArray txtBytes = item.text.toUtf8();
        wlMime.insert("text/uri-list", uriBytes);
        wlMime.insert("text/plain;charset=utf-8", txtBytes);
        wlMime.insert("text/plain", txtBytes);
    } else {
        const QByteArray txtBytes = item.text.toUtf8();
        mime->setText(item.text);
        wlMime.insert("text/plain;charset=utf-8", txtBytes);
        wlMime.insert("text/plain", txtBytes);
        wlMime.insert("UTF8_STRING", txtBytes);
        if (!plainTextOnly && !item.html.isEmpty()) {
            mime->setHtml(item.html);
            wlMime.insert("text/html", item.html.toUtf8());
        }
    }

    if (m_waylandWatcher && m_waylandWatcher->isActive()) {
        // Persist clipboard via zwlr_data_control so it survives hiding the QClip window
        m_waylandWatcher->setSelection(wlMime);
        delete mime;
    } else {
        QClipboard *cb = QApplication::clipboard();
        if (!cb) {
            delete mime;
            return false;
        }
        cb->setMimeData(mime, QClipboard::Clipboard);
    }

    m_db->touchClip(item.id);
    return true;
}

} // namespace qclip
