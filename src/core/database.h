#pragma once

#include "core/clip_item.h"

#include <QList>
#include <QObject>
#include <QSqlDatabase>
#include <QString>

namespace qclip {

class Database : public QObject {
    Q_OBJECT
public:
    explicit Database(QObject *parent = nullptr);
    ~Database() override;

    bool init();

    QString dataDir() const;
    QString imagesDir() const;
    QString thumbsDir() const;
    QString imageFullPath(const QString &relName) const;
    QString thumbFullPath(const QString &relName) const;

    bool upsertClip(ClipItem &item, int maxHistory);
    QList<ClipItem> queryClips(const QString &search, FilterMode filter, int limit = 200) const;
    bool getClipById(qint64 id, ClipItem &outItem) const;
    bool touchClip(qint64 id);
    bool togglePin(qint64 id);
    bool toggleFavorite(qint64 id);
    bool deleteClip(qint64 id);
    bool clearHistory(bool keepPinnedAndFavorites = true);
    int totalCount() const;

signals:
    void dataChanged();

private:
    void pruneHistory(int maxHistory);
    void removeMediaFiles(const QString &imagePath, const QString &thumbPath) const;
    ClipItem itemFromQuery(const class QSqlQuery &q) const;

    QString m_dataDir;
    QString m_imagesDir;
    QString m_thumbsDir;
    QString m_connectionName;
    QSqlDatabase m_db;
};

} // namespace qclip
