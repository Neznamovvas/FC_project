#include "server/storage.h"
#include <iostream>

static const char* SCHEMA_SQL = R"SQL(
CREATE TABLE IF NOT EXISTS users (
    login TEXT PRIMARY KEY,
    salt TEXT NOT NULL,
    hash TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS contacts (
    owner TEXT NOT NULL,
    contact TEXT NOT NULL,
    status TEXT NOT NULL,
    PRIMARY KEY (owner, contact)
);

CREATE TABLE IF NOT EXISTS rooms (
    id TEXT PRIMARY KEY,
    alice TEXT NOT NULL,
    bob TEXT NOT NULL,
    cipher TEXT NOT NULL,
    mode TEXT NOT NULL DEFAULT 'CBC',
    padding TEXT NOT NULL DEFAULT 'PKCS7',
    p TEXT NOT NULL,
    g TEXT NOT NULL,
    state TEXT NOT NULL,
    alice_pub TEXT,
    bob_pub TEXT
);

CREATE TABLE IF NOT EXISTS sessions (
    token_hash TEXT PRIMARY KEY,
    login TEXT NOT NULL,
    expiry INTEGER NOT NULL
);
)SQL";

Storage::Storage(const std::string& db_path) {
    if (sqlite3_open_v2(db_path.c_str(), &db_,
                        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
                        nullptr) != SQLITE_OK)
        throw std::runtime_error("cannot open database: " + db_path);
    sqlite3_busy_timeout(db_, 5000);
    init_schema();
}

Storage::~Storage() {
    if (db_) sqlite3_close(db_);
}

void Storage::init_schema() {
    char* err = nullptr;
    if (sqlite3_exec(db_, SCHEMA_SQL, nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "unknown";
        sqlite3_free(err);
        throw std::runtime_error("schema init failed: " + msg);
    }
    sqlite3_exec(db_, "ALTER TABLE rooms ADD COLUMN mode TEXT NOT NULL DEFAULT 'CBC';",
                 nullptr, nullptr, nullptr);
    sqlite3_exec(db_, "ALTER TABLE rooms ADD COLUMN padding TEXT NOT NULL DEFAULT 'PKCS7';",
                 nullptr, nullptr, nullptr);
}