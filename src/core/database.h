#pragma once

#include "core/clip_item.h"

#include <QList>
#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QStringList>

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
    QList<ClipItem> queryClips(const QString &search,
                               FilterMode filter,
                               const QString &tagFilter = QString(),
                               int limit = 250) const;
    bool getClipById(qint64 id, ClipItem &outItem) const;
    bool touchClip(qint64 id);
    bool togglePin(qint64 id);
    bool toggleFavorite(qint64 id);
    bool updateClipMeta(qint64 id, const QString &note, const QString &tags);
    bool updateClipText(qint64 id, const QString &newText);
    bool deleteClip(qint64 id);
    bool clearHistory(bool keepPinnedAndFavorites = true);

    QStringList allTags() const;
    StorageStats storageStats() const;
    int totalCount() const;

    bool exportJson(const QString &filePath, int *exportedCount = nullptr) const;
    bool importJson(const QString &filePath, int *importedCount = nullptr);

signals:
    void dataChanged();

private:
    void migrateSchema();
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
