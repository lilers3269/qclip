#include "core/database.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>

namespace qclip {

namespace {

inline QString nonNull(const QString &s)
{
    return s.isNull() ? QStringLiteral("") : s;
}

QString normalizeTags(const QString &rawTags)
{
    QStringList cleaned;
    QString normalized = rawTags;
    normalized.replace(QStringLiteral("，"), ",");
    normalized.replace(';', ',');
    for (const QString &part : normalized.split(',', QString::SkipEmptyParts)) {
        const QString t = part.trimmed();
        if (!t.isEmpty() && !cleaned.contains(t)) {
            cleaned.append(t);
        }
    }
    return cleaned.join(',');
}

} // namespace

Database::Database(QObject *parent)
    : QObject(parent)
    , m_connectionName("qclip_main_db")
{
}

Database::~Database()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool Database::init()
{
    m_dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (m_dataDir.isEmpty()) {
        m_dataDir = QDir::homePath() + "/.local/share/qclip";
    }
    m_imagesDir = m_dataDir + "/images";
    m_thumbsDir = m_dataDir + "/thumbs";

    QDir().mkpath(m_dataDir);
    QDir().mkpath(m_imagesDir);
    QDir().mkpath(m_thumbsDir);

    if (QSqlDatabase::contains(m_connectionName)) {
        m_db = QSqlDatabase::database(m_connectionName);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    }

    m_db.setDatabaseName(m_dataDir + "/qclip.db");
    if (!m_db.open()) {
        qWarning() << "Failed to open SQLite database:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery q(m_db);
    q.exec("PRAGMA journal_mode=WAL;");
    q.exec("PRAGMA synchronous=NORMAL;");
    q.exec("PRAGMA foreign_keys=ON;");

    const char *createTableSql =
        "CREATE TABLE IF NOT EXISTS clips ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  type INTEGER NOT NULL,"
        "  text TEXT NOT NULL DEFAULT '',"
        "  html TEXT NOT NULL DEFAULT '',"
        "  image_path TEXT NOT NULL DEFAULT '',"
        "  thumb_path TEXT NOT NULL DEFAULT '',"
        "  content_hash TEXT NOT NULL UNIQUE,"
        "  source_app TEXT NOT NULL DEFAULT '',"
        "  note TEXT NOT NULL DEFAULT '',"
        "  tags TEXT NOT NULL DEFAULT '',"
        "  image_width INTEGER NOT NULL DEFAULT 0,"
        "  image_height INTEGER NOT NULL DEFAULT 0,"
        "  byte_size INTEGER NOT NULL DEFAULT 0,"
        "  copy_count INTEGER NOT NULL DEFAULT 1,"
        "  pinned INTEGER NOT NULL DEFAULT 0,"
        "  favorite INTEGER NOT NULL DEFAULT 0,"
        "  created_at INTEGER NOT NULL,"
        "  updated_at INTEGER NOT NULL"
        ");";

    if (!q.exec(createTableSql)) {
        qWarning() << "Failed to create clips table:" << q.lastError().text();
        return false;
    }

    migrateSchema();

    q.exec("CREATE INDEX IF NOT EXISTS idx_clips_order ON clips(pinned DESC, updated_at DESC);");
    q.exec("CREATE INDEX IF NOT EXISTS idx_clips_type ON clips(type);");
    q.exec("CREATE INDEX IF NOT EXISTS idx_clips_fav ON clips(favorite);");

    return true;
}

void Database::migrateSchema()
{
    QSet<QString> cols;
    QSqlQuery info(m_db);
    if (info.exec("PRAGMA table_info(clips);")) {
        while (info.next()) {
            cols.insert(info.value(1).toString().toLower());
        }
    }

    QSqlQuery alter(m_db);
    if (!cols.contains("note")) {
        alter.exec("ALTER TABLE clips ADD COLUMN note TEXT NOT NULL DEFAULT '';");
    }
    if (!cols.contains("tags")) {
        alter.exec("ALTER TABLE clips ADD COLUMN tags TEXT NOT NULL DEFAULT '';");
    }
    if (!cols.contains("copy_count")) {
        alter.exec("ALTER TABLE clips ADD COLUMN copy_count INTEGER NOT NULL DEFAULT 1;");
    }
}

QString Database::dataDir() const { return m_dataDir; }
QString Database::imagesDir() const { return m_imagesDir; }
QString Database::thumbsDir() const { return m_thumbsDir; }

QString Database::imageFullPath(const QString &relName) const
{
    if (relName.isEmpty()) return QString();
    return m_imagesDir + "/" + relName;
}

QString Database::thumbFullPath(const QString &relName) const
{
    if (relName.isEmpty()) return QString();
    return m_thumbsDir + "/" + relName;
}

bool Database::upsertClip(ClipItem &item, int maxHistory)
{
    if (!m_db.isOpen() || item.contentHash.isEmpty()) {
        return false;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (item.createdAt == 0) item.createdAt = now;
    item.updatedAt = now;

    {
        QSqlQuery check(m_db);
        check.prepare("SELECT id, pinned, favorite, note, tags, copy_count FROM clips WHERE content_hash = ?;");
        check.addBindValue(nonNull(item.contentHash));
        if (check.exec() && check.next()) {
            const qint64 existingId = check.value(0).toLongLong();
            QSqlQuery upd(m_db);
            upd.prepare(
                "UPDATE clips SET updated_at = ?, copy_count = copy_count + 1, "
                "source_app = CASE WHEN ? != '' THEN ? ELSE source_app END WHERE id = ?;");
            upd.addBindValue(now);
            upd.addBindValue(nonNull(item.sourceApp));
            upd.addBindValue(nonNull(item.sourceApp));
            upd.addBindValue(existingId);
            if (!upd.exec()) {
                qWarning() << "Failed to update duplicate clip:" << upd.lastError().text();
                return false;
            }
            item.id = existingId;
            item.pinned = check.value(1).toInt() != 0;
            item.favorite = check.value(2).toInt() != 0;
            item.note = check.value(3).toString();
            item.tags = check.value(4).toString();
            item.copyCount = check.value(5).toInt() + 1;
            emit dataChanged();
            return true;
        }
    }

    QSqlQuery ins(m_db);
    ins.prepare(
        "INSERT INTO clips ("
        "  type, text, html, image_path, thumb_path, content_hash, source_app, note, tags,"
        "  image_width, image_height, byte_size, copy_count, pinned, favorite, created_at, updated_at"
        ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);"
    );
    ins.addBindValue(static_cast<int>(item.type));
    ins.addBindValue(nonNull(item.text));
    ins.addBindValue(nonNull(item.html));
    ins.addBindValue(nonNull(item.imagePath));
    ins.addBindValue(nonNull(item.thumbPath));
    ins.addBindValue(nonNull(item.contentHash));
    ins.addBindValue(nonNull(item.sourceApp));
    ins.addBindValue(nonNull(item.note));
    ins.addBindValue(nonNull(normalizeTags(item.tags)));
    ins.addBindValue(item.imageWidth);
    ins.addBindValue(item.imageHeight);
    ins.addBindValue(item.byteSize);
    ins.addBindValue(qMax(1, item.copyCount));
    ins.addBindValue(item.pinned ? 1 : 0);
    ins.addBindValue(item.favorite ? 1 : 0);
    ins.addBindValue(item.createdAt);
    ins.addBindValue(item.updatedAt);

    if (!ins.exec()) {
        qWarning() << "Failed to insert clip:" << ins.lastError().text();
        return false;
    }

    item.id = ins.lastInsertId().toLongLong();
    pruneHistory(maxHistory);
    emit dataChanged();
    return true;
}

ClipItem Database::itemFromQuery(const QSqlQuery &q) const
{
    ClipItem item;
    item.id = q.value(0).toLongLong();
    item.type = static_cast<ClipType>(q.value(1).toInt());
    item.text = q.value(2).toString();
    item.html = q.value(3).toString();
    item.imagePath = q.value(4).toString();
    item.thumbPath = q.value(5).toString();
    item.contentHash = q.value(6).toString();
    item.sourceApp = q.value(7).toString();
    item.note = q.value(8).toString();
    item.tags = q.value(9).toString();
    item.imageWidth = q.value(10).toInt();
    item.imageHeight = q.value(11).toInt();
    item.byteSize = q.value(12).toLongLong();
    item.copyCount = q.value(13).toInt();
    item.pinned = q.value(14).toInt() != 0;
    item.favorite = q.value(15).toInt() != 0;
    item.createdAt = q.value(16).toLongLong();
    item.updatedAt = q.value(17).toLongLong();
    return item;
}

QList<ClipItem> Database::queryClips(const QString &search,
                                     FilterMode filter,
                                     const QString &tagFilter,
                                     int limit) const
{
    QList<ClipItem> result;
    if (!m_db.isOpen()) return result;

    QString sql =
        "SELECT id, type, text, html, image_path, thumb_path, content_hash, source_app, note, tags,"
        "       image_width, image_height, byte_size, copy_count, pinned, favorite, created_at, updated_at "
        "FROM clips WHERE 1=1";

    switch (filter) {
    case FilterMode::Text:
        sql += " AND type IN (0, 3, 4)";
        break;
    case FilterMode::Image:
        sql += " AND type = 1";
        break;
    case FilterMode::Files:
        sql += " AND type = 2";
        break;
    case FilterMode::Favorite:
        sql += " AND favorite = 1";
        break;
    case FilterMode::All:
    default:
        break;
    }

    const QString trimmedTag = tagFilter.trimmed();
    if (!trimmedTag.isEmpty()) {
        sql += " AND (',' || tags || ',') LIKE ?";
    }

    const QString trimmed = search.trimmed();
    if (!trimmed.isEmpty()) {
        sql += " AND (LOWER(text) LIKE LOWER(?) OR LOWER(note) LIKE LOWER(?) "
               "OR LOWER(tags) LIKE LOWER(?) OR LOWER(source_app) LIKE LOWER(?))";
    }

    sql += " ORDER BY pinned DESC, updated_at DESC LIMIT ?;";

    QSqlQuery q(m_db);
    q.prepare(sql);
    if (!trimmedTag.isEmpty()) {
        q.addBindValue("%," + trimmedTag + ",%");
    }
    if (!trimmed.isEmpty()) {
        const QString pattern = "%" + trimmed + "%";
        q.addBindValue(pattern);
        q.addBindValue(pattern);
        q.addBindValue(pattern);
        q.addBindValue(pattern);
    }
    q.addBindValue(limit);

    if (q.exec()) {
        while (q.next()) {
            result.append(itemFromQuery(q));
        }
    } else {
        qWarning() << "queryClips failed:" << q.lastError().text();
    }

    return result;
}

bool Database::getClipById(qint64 id, ClipItem &outItem) const
{
    if (!m_db.isOpen()) return false;
    QSqlQuery q(m_db);
    q.prepare(
        "SELECT id, type, text, html, image_path, thumb_path, content_hash, source_app, note, tags,"
        "       image_width, image_height, byte_size, copy_count, pinned, favorite, created_at, updated_at "
        "FROM clips WHERE id = ?;"
    );
    q.addBindValue(id);
    if (q.exec() && q.next()) {
        outItem = itemFromQuery(q);
        return true;
    }
    return false;
}

bool Database::touchClip(qint64 id)
{
    if (!m_db.isOpen()) return false;
    QSqlQuery q(m_db);
    q.prepare("UPDATE clips SET updated_at = ?, copy_count = copy_count + 1 WHERE id = ?;");
    q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    q.addBindValue(id);
    if (q.exec()) {
        emit dataChanged();
        return true;
    }
    return false;
}

bool Database::togglePin(qint64 id)
{
    if (!m_db.isOpen()) return false;
    QSqlQuery q(m_db);
    q.prepare("UPDATE clips SET pinned = CASE WHEN pinned = 0 THEN 1 ELSE 0 END WHERE id = ?;");
    q.addBindValue(id);
    if (q.exec()) {
        emit dataChanged();
        return true;
    }
    return false;
}

bool Database::toggleFavorite(qint64 id)
{
    if (!m_db.isOpen()) return false;
    QSqlQuery q(m_db);
    q.prepare("UPDATE clips SET favorite = CASE WHEN favorite = 0 THEN 1 ELSE 0 END WHERE id = ?;");
    q.addBindValue(id);
    if (q.exec()) {
        emit dataChanged();
        return true;
    }
    return false;
}

bool Database::updateClipMeta(qint64 id, const QString &note, const QString &tags)
{
    if (!m_db.isOpen()) return false;
    QSqlQuery q(m_db);
    q.prepare("UPDATE clips SET note = ?, tags = ? WHERE id = ?;");
    q.addBindValue(nonNull(note.trimmed()));
    q.addBindValue(nonNull(normalizeTags(tags)));
    q.addBindValue(id);
    if (q.exec()) {
        emit dataChanged();
        return true;
    }
    qWarning() << "updateClipMeta failed:" << q.lastError().text();
    return false;
}

bool Database::updateClipText(qint64 id, const QString &newText)
{
    if (!m_db.isOpen() || newText.trimmed().isEmpty()) return false;
    const QByteArray utf8 = newText.toUtf8();
    const QString newHash = QString::fromLatin1(
        QCryptographicHash::hash(QByteArray("TEXT:") + utf8, QCryptographicHash::Sha256).toHex());

    QSqlQuery q(m_db);
    q.prepare("UPDATE clips SET text = ?, html = '', byte_size = ?, content_hash = ?, updated_at = ? WHERE id = ?;");
    q.addBindValue(nonNull(newText));
    q.addBindValue(utf8.size());
    q.addBindValue(newHash);
    q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    q.addBindValue(id);
    if (!q.exec()) {
        // Fallback if hash collides with another row: update text without changing hash
        QSqlQuery fallback(m_db);
        fallback.prepare("UPDATE clips SET text = ?, html = '', byte_size = ?, updated_at = ? WHERE id = ?;");
        fallback.addBindValue(nonNull(newText));
        fallback.addBindValue(utf8.size());
        fallback.addBindValue(QDateTime::currentMSecsSinceEpoch());
        fallback.addBindValue(id);
        if (!fallback.exec()) {
            qWarning() << "updateClipText failed:" << fallback.lastError().text();
            return false;
        }
    }
    emit dataChanged();
    return true;
}

bool Database::deleteClip(qint64 id)
{
    if (!m_db.isOpen()) return false;
    QString imgPath;
    QString thumbPath;
    {
        QSqlQuery sel(m_db);
        sel.prepare("SELECT image_path, thumb_path FROM clips WHERE id = ?;");
        sel.addBindValue(id);
        if (sel.exec() && sel.next()) {
            imgPath = sel.value(0).toString();
            thumbPath = sel.value(1).toString();
        }
    }

    QSqlQuery del(m_db);
    del.prepare("DELETE FROM clips WHERE id = ?;");
    del.addBindValue(id);
    if (del.exec()) {
        removeMediaFiles(imgPath, thumbPath);
        emit dataChanged();
        return true;
    }
    return false;
}

bool Database::clearHistory(bool keepPinnedAndFavorites)
{
    if (!m_db.isOpen()) return false;
    const QString whereClause = keepPinnedAndFavorites
        ? "WHERE pinned = 0 AND favorite = 0"
        : "";

    QList<QPair<QString, QString>> filesToDelete;
    {
        QSqlQuery sel(m_db);
        if (sel.exec("SELECT image_path, thumb_path FROM clips " + whereClause + ";")) {
            while (sel.next()) {
                filesToDelete.append(qMakePair(sel.value(0).toString(), sel.value(1).toString()));
            }
        }
    }

    QSqlQuery del(m_db);
    if (!del.exec("DELETE FROM clips " + whereClause + ";")) {
        qWarning() << "clearHistory failed:" << del.lastError().text();
        return false;
    }

    for (const auto &pair : filesToDelete) {
        removeMediaFiles(pair.first, pair.second);
    }

    emit dataChanged();
    return true;
}

QStringList Database::allTags() const
{
    QStringList result;
    if (!m_db.isOpen()) return result;
    QSqlQuery q(m_db);
    if (q.exec("SELECT tags FROM clips WHERE tags != '';")) {
        while (q.next()) {
            for (const QString &t : q.value(0).toString().split(',', QString::SkipEmptyParts)) {
                const QString trimmed = t.trimmed();
                if (!trimmed.isEmpty() && !result.contains(trimmed)) {
                    result.append(trimmed);
                }
            }
        }
    }
    result.sort();
    return result;
}

StorageStats Database::storageStats() const
{
    StorageStats st;
    if (!m_db.isOpen()) return st;
    QSqlQuery q(m_db);
    if (q.exec("SELECT COUNT(*), SUM(favorite), SUM(pinned), SUM(CASE WHEN type = 1 THEN 1 ELSE 0 END) FROM clips;") && q.next()) {
        st.totalItems = q.value(0).toInt();
        st.favoriteItems = q.value(1).toInt();
        st.pinnedItems = q.value(2).toInt();
        st.imageItems = q.value(3).toInt();
    }

    st.dbBytes = QFileInfo(m_dataDir + "/qclip.db").size();
    for (const QString &dirPath : {m_imagesDir, m_thumbsDir}) {
        QDir dir(dirPath);
        for (const QFileInfo &fi : dir.entryInfoList(QDir::Files)) {
            st.mediaBytes += fi.size();
        }
    }
    return st;
}

int Database::totalCount() const
{
    if (!m_db.isOpen()) return 0;
    QSqlQuery q(m_db);
    if (q.exec("SELECT COUNT(*) FROM clips;") && q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

bool Database::exportJson(const QString &filePath, int *exportedCount) const
{
    if (!m_db.isOpen()) return false;
    const QList<ClipItem> items = queryClips(QString(), FilterMode::All, QString(), 5000);
    QJsonArray arr;
    for (const ClipItem &it : items) {
        if (it.type == ClipType::Image) continue; // text/files/links/colors portable backup
        QJsonObject obj;
        obj["type"] = static_cast<int>(it.type);
        obj["text"] = it.text;
        obj["html"] = it.html;
        obj["contentHash"] = it.contentHash;
        obj["sourceApp"] = it.sourceApp;
        obj["note"] = it.note;
        obj["tags"] = it.tags;
        obj["copyCount"] = it.copyCount;
        obj["pinned"] = it.pinned;
        obj["favorite"] = it.favorite;
        obj["createdAt"] = static_cast<double>(it.createdAt);
        obj["updatedAt"] = static_cast<double>(it.updatedAt);
        arr.append(obj);
    }

    QJsonObject root;
    root["format"] = "qclip-backup-v1";
    root["exportedAt"] = static_cast<double>(QDateTime::currentMSecsSinceEpoch());
    root["items"] = arr;

    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
    if (exportedCount) *exportedCount = arr.size();
    return true;
}

bool Database::importJson(const QString &filePath, int *importedCount)
{
    if (!m_db.isOpen()) return false;
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject()) return false;

    const QJsonArray arr = doc.object().value("items").toArray();
    int count = 0;
    for (const QJsonValue &v : arr) {
        if (!v.isObject()) continue;
        const QJsonObject obj = v.toObject();
        ClipItem it;
        it.type = static_cast<ClipType>(obj.value("type").toInt(0));
        it.text = obj.value("text").toString();
        it.html = obj.value("html").toString();
        it.sourceApp = obj.value("sourceApp").toString();
        it.note = obj.value("note").toString();
        it.tags = obj.value("tags").toString();
        it.copyCount = qMax(1, obj.value("copyCount").toInt(1));
        it.pinned = obj.value("pinned").toBool(false);
        it.favorite = obj.value("favorite").toBool(false);
        it.createdAt = static_cast<qint64>(obj.value("createdAt").toDouble(0));
        it.updatedAt = static_cast<qint64>(obj.value("updatedAt").toDouble(0));
        it.byteSize = it.text.toUtf8().size();
        it.contentHash = obj.value("contentHash").toString();
        if (it.contentHash.isEmpty() && !it.text.isEmpty()) {
            it.contentHash = QString::fromLatin1(
                QCryptographicHash::hash(QByteArray("TEXT:") + it.text.toUtf8(), QCryptographicHash::Sha256).toHex());
        }
        if (!it.contentHash.isEmpty() && upsertClip(it, 5000)) {
            if (!it.note.isEmpty() || !it.tags.isEmpty()) {
                updateClipMeta(it.id, it.note, it.tags);
            }
            ++count;
        }
    }
    if (importedCount) *importedCount = count;
    return true;
}

void Database::pruneHistory(int maxHistory)
{
    if (!m_db.isOpen() || maxHistory <= 0) return;

    QSqlQuery sel(m_db);
    sel.prepare(
        "SELECT id, image_path, thumb_path FROM clips "
        "WHERE pinned = 0 AND favorite = 0 "
        "ORDER BY updated_at DESC LIMIT -1 OFFSET ?;"
    );
    sel.addBindValue(maxHistory);

    QList<qint64> idsToDelete;
    QList<QPair<QString, QString>> filesToDelete;
    if (sel.exec()) {
        while (sel.next()) {
            idsToDelete.append(sel.value(0).toLongLong());
            filesToDelete.append(qMakePair(sel.value(1).toString(), sel.value(2).toString()));
        }
    }

    if (idsToDelete.isEmpty()) return;

    m_db.transaction();
    QSqlQuery del(m_db);
    del.prepare("DELETE FROM clips WHERE id = ?;");
    for (qint64 id : idsToDelete) {
        del.addBindValue(id);
        del.exec();
    }
    m_db.commit();

    for (const auto &pair : filesToDelete) {
        removeMediaFiles(pair.first, pair.second);
    }
}

void Database::removeMediaFiles(const QString &imagePath, const QString &thumbPath) const
{
    if (!imagePath.isEmpty()) {
        QFile::remove(imageFullPath(imagePath));
    }
    if (!thumbPath.isEmpty()) {
        QFile::remove(thumbFullPath(thumbPath));
    }
}

} // namespace qclip
