#include "core/clipboard_manager.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/x11_helper.h"

#include <QApplication>
#include <QBuffer>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDateTime>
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
    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(60);
    connect(&m_debounceTimer, &QTimer::timeout, this, &ClipboardManager::processClipboard);
}

void ClipboardManager::start()
{
    QClipboard *cb = QApplication::clipboard();
    connect(cb, &QClipboard::dataChanged, this, &ClipboardManager::onClipboardDataChanged);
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

    // Detect active source application (best effort via X11)
    const quint64 activeWin = X11Helper::activeWindowId();
    if (activeWin != 0) {
        item.sourceApp = X11Helper::windowAppClass(activeWin);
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
                item.text = QString("图片 %1×%2").arg(img.width()).arg(img.height());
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
            // Cap stored HTML at 256 KB to keep SQLite snappy
            if (html.toUtf8().size() <= 256 * 1024) {
                item.html = html;
            }
        }
        item.byteSize = text.toUtf8().size();
        item.contentHash = sha256Hex(QByteArray("TEXT:") + text.toUtf8());
    }

    if (item.contentHash.isEmpty()) {
        return;
    }

    // Ignore self-writes triggered by applyToClipboard
    if (item.contentHash == m_ignoreHash && now < m_ignoreUntilMs) {
        return;
    }

    if (m_db->upsertClip(item, m_settings->maxHistory())) {
        emit itemCaptured(item);
    }
}

bool ClipboardManager::applyToClipboard(const ClipItem &item, bool plainTextOnly)
{
    QClipboard *cb = QApplication::clipboard();
    if (!cb) return false;

    auto *mime = new QMimeData();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_ignoreHash = item.contentHash;
    m_ignoreUntilMs = now + 1200;

    if (item.type == ClipType::Image && !plainTextOnly) {
        const QString path = m_db->imageFullPath(item.imagePath);
        QImage img(path);
        if (img.isNull()) {
            delete mime;
            return false;
        }
        mime->setImageData(img);
    } else if (item.type == ClipType::Files && !plainTextOnly) {
        const QStringList paths = item.text.split('\n', QString::SkipEmptyParts);
        QList<QUrl> urls;
        for (const QString &p : paths) {
            urls.append(QUrl::fromLocalFile(p));
        }
        mime->setUrls(urls);
        mime->setText(item.text);
    } else {
        mime->setText(item.text);
        if (!plainTextOnly && !item.html.isEmpty()) {
            mime->setHtml(item.html);
        }
    }

    cb->setMimeData(mime, QClipboard::Clipboard);
    m_db->touchClip(item.id);
    return true;
}

} // namespace qclip
