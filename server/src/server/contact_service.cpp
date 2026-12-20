#include "server/contact_service.h"
#include <map>

bool ContactService::request_contact(const std::string& owner,
                                     const std::string& contact,
                                     std::string& error) {
    if (owner == contact) { error = "cannot add yourself"; return false; }
    if (owner.empty() || contact.empty()) { error = "empty login"; return false; }

    sqlite3* db = storage_.db();

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db,
        "SELECT 1 FROM users WHERE login = ?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, contact.c_str(), -1, SQLITE_TRANSIENT);
    bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    if (!exists) { error = "user not found"; return false; }

    sqlite3_prepare_v2(db,
        "SELECT status FROM contacts WHERE owner=? AND contact=?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, owner.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, contact.c_str(), -1, SQLITE_TRANSIENT);
    bool already_accepted = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* st = (const char*)sqlite3_column_text(stmt, 0);
        if (st && std::string(st) == "accepted") already_accepted = true;
    }
    sqlite3_finalize(stmt);
    if (already_accepted) { error = "already a contact"; return false; }

    
    sqlite3_prepare_v2(db,
        "SELECT status FROM contacts WHERE owner=? AND contact=?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, contact.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, owner.c_str(), -1, SQLITE_TRANSIENT);
    bool reverse_pending = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* st = (const char*)sqlite3_column_text(stmt, 0);
        if (st && std::string(st) == "pending") reverse_pending = true;
    }
    sqlite3_finalize(stmt);
    if (reverse_pending) { error = "incoming request already exists"; return false; }

    sqlite3_prepare_v2(db,
        "INSERT OR REPLACE INTO contacts(owner, contact, status) VALUES(?,?, 'pending')",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, owner.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, contact.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) { error = "request failed"; return false; }
    return true;
}

bool ContactService::accept_contact(const std::string& owner,
                                    const std::string& contact,
                                    std::string& error) {
    sqlite3* db = storage_.db();
    sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr);

    sqlite3_stmt* stmt = nullptr;
    
    sqlite3_prepare_v2(db,
        "UPDATE contacts SET status='accepted' "
        "WHERE owner=? AND contact=? AND status='pending'",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, contact.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, owner.c_str(),   -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE || sqlite3_changes(db) == 0) {
        sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
        error = "no pending request from this user";
        return false;
    }

    sqlite3_prepare_v2(db,
        "INSERT OR REPLACE INTO contacts(owner, contact, status) VALUES(?,?, 'accepted')",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, owner.c_str(),   -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, contact.c_str(), -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
        error = "accept failed";
        return false;
    }

    sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr);
    return true;
}

bool ContactService::reject_contact(const std::string& owner,
                                    const std::string& contact,
                                    std::string& error) {
    sqlite3* db = storage_.db();
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db,
        "DELETE FROM contacts WHERE owner=? AND contact=? AND status='pending'",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, contact.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, owner.c_str(),   -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE || sqlite3_changes(db) == 0) {
        error = "no pending request from this user";
        return false;
    }
    return true;
}

bool ContactService::delete_contact(const std::string& owner,
                                    const std::string& contact,
                                    std::string& error) {
    sqlite3* db = storage_.db();
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db,
        "DELETE FROM contacts WHERE (owner=? AND contact=?) OR (owner=? AND contact=?)",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, owner.c_str(),   -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, contact.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, contact.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, owner.c_str(),   -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) { error = "delete failed"; return false; }
    return true;
}

std::vector<ContactEntry> ContactService::list_contacts(const std::string& owner) {
    std::vector<ContactEntry> result;
    sqlite3* db = storage_.db();

    std::map<std::string, ContactEntry> byLogin;

    auto put = [&](const std::string& login,
                   const std::string& status,
                   const std::string& direction) {
        auto it = byLogin.find(login);
        if (it == byLogin.end()) {
            ContactEntry e;
            e.login = login;
            e.status = status;
            e.direction = direction;
            byLogin[login] = e;
            return;
        }
        auto rank = [](const std::string& dir, const std::string& st) -> int {
            int s = (st == "accepted") ? 2 : 1;
            int d = (dir == "mutual") ? 3 : (dir == "incoming") ? 2 : 1;
            return s * 10 + d;
        };
        if (rank(direction, status) > rank(it->second.direction, it->second.status)) {
            it->second.status = status;
            it->second.direction = direction;
        }
    };

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db,
        "SELECT owner, contact, status FROM contacts WHERE owner=? OR contact=?",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, owner.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, owner.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* o = (const char*)sqlite3_column_text(stmt, 0);
        const char* c = (const char*)sqlite3_column_text(stmt, 1);
        const char* s = (const char*)sqlite3_column_text(stmt, 2);
        std::string rowOwner = o ? o : "";
        std::string rowContact = c ? c : "";
        std::string rowStatus = s ? s : "";

        if (rowOwner == owner) {
            put(rowContact, rowStatus,
                rowStatus == "accepted" ? "mutual" : "outgoing");
        } else if (rowContact == owner) {
            put(rowOwner, rowStatus,
                rowStatus == "accepted" ? "mutual" : "incoming");
        }
    }
    sqlite3_finalize(stmt);

    for (auto& kv : byLogin)
        result.push_back(kv.second);
    return result;
}