#include "ui/clip_list_model.h"
#include "core/database.h"

namespace qclip {

ClipListModel::ClipListModel(Database *db, QObject *parent)
    : QAbstractListModel(parent)
    , m_db(db)
{
}

int ClipListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) return 0;
    return m_items.size();
}

QVariant ClipListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return QVariant();
    }
    const ClipItem &item = m_items.at(index.row());
    if (role == Qt::DisplayRole) {
        return item.text;
    }
    if (role == Qt::UserRole) {
        return item.id;
    }
    return QVariant();
}

void ClipListModel::setItems(const QList<ClipItem> &items)
{
    beginResetModel();
    m_items = items;
    if (m_thumbCache.size() > 256) {
        m_thumbCache.clear();
    }
    endResetModel();
}

const ClipItem *ClipListModel::itemAt(int row) const
{
    if (row < 0 || row >= m_items.size()) return nullptr;
    return &m_items.at(row);
}

QPixmap ClipListModel::thumbnailFor(const ClipItem &item) const
{
    if (item.type != ClipType::Image) return QPixmap();
    const QString key = !item.thumbPath.isEmpty() ? item.thumbPath : item.imagePath;
    if (key.isEmpty()) return QPixmap();

    auto it = m_thumbCache.find(key);
    if (it != m_thumbCache.end()) {
        return it.value();
    }

    QString fullPath = !item.thumbPath.isEmpty()
        ? m_db->thumbFullPath(item.thumbPath)
        : m_db->imageFullPath(item.imagePath);
    QPixmap pm(fullPath);
    m_thumbCache.insert(key, pm);
    return pm;
}

} // namespace qclip
