#include "client/local_db.h"
extern "C" {
#include "sqlite3.h"
}
#include <stdexcept>

struct LocalDb::Impl {
    sqlite3* db = nullptr;
    ~Impl() { if (db) sqlite3_close(db); }
};

LocalDb::LocalDb(const QString& path) : impl_(new Impl) {
    if (sqlite3_open(path.toUtf8().constData(), &impl_->db) != SQLITE_OK)
        throw std::runtime_error("LocalDb: cannot open DB");

    const char* sql =
        "CREATE TABLE IF NOT EXISTS local_messages("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  room_id TEXT NOT NULL,"
        "  outgoing INTEGER NOT NULL,"
        "  type TEXT NOT NULL DEFAULT 'text',"
        "  name TEXT NOT NULL DEFAULT '',"
        "  content BLOB NOT NULL,"
        "  ts INTEGER NOT NULL"
        ");";
    char* err = nullptr;
    sqlite3_exec(impl_->db, sql, nullptr, nullptr, &err);
    if (err) { sqlite3_free(err); }

    sqlite3_exec(impl_->db, "ALTER TABLE local_messages ADD COLUMN type TEXT NOT NULL DEFAULT 'text';",
                 nullptr, nullptr, nullptr);
    sqlite3_exec(impl_->db, "ALTER TABLE local_messages ADD COLUMN name TEXT NOT NULL DEFAULT '';",
                 nullptr, nullptr, nullptr);
}

LocalDb::~LocalDb() { delete impl_; }

void LocalDb::saveMessage(const QString& roomId, bool outgoing,
                          const QString& type, const QString& name,
                          const QByteArray& content) {
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(impl_->db,
        "INSERT INTO local_messages(room_id, outgoing, type, name, content, ts) "
        "VALUES(?,?,?,?,?, strftime('%s','now'))", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, roomId.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, outgoing ? 1 : 0);
    sqlite3_bind_text(stmt, 3, type.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, name.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_blob(stmt, 5, content.constData(), content.size(), SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

QList<LocalMessage> LocalDb::loadMessages(const QString& roomId) {
    QList<LocalMessage> result;
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(impl_->db,
        "SELECT outgoing, type, name, content FROM local_messages "
        "WHERE room_id=? ORDER BY id", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, roomId.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        LocalMessage m;
        m.outgoing = sqlite3_column_int(stmt, 0) != 0;
        const char* t = (const char*)sqlite3_column_text(stmt, 1);
        const char* n = (const char*)sqlite3_column_text(stmt, 2);
        m.type = t ? QString::fromUtf8(t) : "text";
        m.name = n ? QString::fromUtf8(n) : "";
        const void* b = sqlite3_column_blob(stmt, 3);
        int len = sqlite3_column_bytes(stmt, 3);
        m.content = QByteArray(static_cast<const char*>(b), len);
        result.append(m);
    }
    sqlite3_finalize(stmt);
    return result;
}