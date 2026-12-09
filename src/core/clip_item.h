#pragma once

#include <QString>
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
    int imageWidth = 0;
    int imageHeight = 0;
    qint64 byteSize = 0;
    bool pinned = false;
    bool favorite = false;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;
};

} // namespace qclip
