#pragma once

#include "core/clip_item.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QPixmap>

namespace qclip {

class Database;

class ClipListModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit ClipListModel(Database *db, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    void setItems(const QList<ClipItem> &items);
    const ClipItem *itemAt(int row) const;
    QPixmap thumbnailFor(const ClipItem &item) const;

private:
    Database *m_db;
    QList<ClipItem> m_items;
    mutable QHash<QString, QPixmap> m_thumbCache;
};

} // namespace qclip
