#pragma once

#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace qclip {

enum class ClipType : int {
    Text = 0,
    Image = 1,
    Files = 2,
    Color = 3,
    Link = 4
};

enum class FilterMode : int {
    All = 0,
    Text = 1,
    Image = 2,
    Files = 3,
    Favorite = 4
};

struct ClipItem {
    qint64 id = 0;
    ClipType type = ClipType::Text;
    QString text;
    QString html;
    QString imagePath;
    QString thumbPath;
    QString contentHash;
    QString sourceApp;
    QString note;
    QString tags; // comma-separated tag names
    int imageWidth = 0;
    int imageHeight = 0;
    qint64 byteSize = 0;
    int copyCount = 1;
    bool pinned = false;
    bool favorite = false;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;

    QStringList tagList() const
    {
        QStringList out;
        for (const QString &raw : tags.split(',', QString::SkipEmptyParts)) {
            const QString t = raw.trimmed();
            if (!t.isEmpty() && !out.contains(t)) {
                out.append(t);
            }
        }
        return out;
    }
};

struct StorageStats {
    int totalItems = 0;
    int favoriteItems = 0;
    int pinnedItems = 0;
    int imageItems = 0;
    qint64 mediaBytes = 0;
    qint64 dbBytes = 0;
};

} // namespace qclip
