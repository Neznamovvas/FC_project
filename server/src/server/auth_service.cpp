#include "server/auth_service.h"
#include "server/sha256.h"
#include <random>
#include <ctime>

namespace {

std::string random_hex(size_t n) {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<int> d(0, 255);
    static const char* H = "0123456789abcdef";
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        uint8_t b = (uint8_t)d(gen);
        s.push_back(H[b >> 4]);
        s.push_back(H[b & 0xF]);
    }
    return s;
}

}

bool AuthService::register_user(const std::string& login,
                                const std::string& password,
                                std::string& error) {
    if (login.empty() || password.empty()) {
        error = "empty login or password";
        return false;
    }

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "SELECT 1 FROM users WHERE login = ?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, login.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        sqlite3_finalize(stmt);
        error = "login already exists";
        return false;
    }
    sqlite3_finalize(stmt);

    std::string salt = random_hex(16);
    auto h = Sha256::hash(salt + password);
    std::string hash = Sha256::to_hex(h);

    sqlite3_prepare_v2(storage_.db(),
        "INSERT INTO users(login, salt, hash) VALUES(?,?,?)", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, login.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, salt.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, hash.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        error = "insert failed";
        return false;
    }
    return true;
}

bool AuthService::login_user(const std::string& login,
                             const std::string& password,
                             std::string& token,
                             std::string& error) {
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "SELECT salt, hash FROM users WHERE login = ?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, login.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        error = "invalid login or password";
        return false;
    }

    std::string salt = (const char*)sqlite3_column_text(stmt, 0);
    std::string hash = (const char*)sqlite3_column_text(stmt, 1);
    sqlite3_finalize(stmt);

    auto h = Sha256::hash(salt + password);
    std::string check = Sha256::to_hex(h);

    if (check != hash) {
        error = "invalid login or password";
        return false;
    }

    std::string raw_token = random_hex(32);
    std::string token_hash = Sha256::to_hex(Sha256::hash(raw_token));
    long long expiry = (long long)time(nullptr) + 3600;

    sqlite3_prepare_v2(storage_.db(),
        "INSERT INTO sessions(token_hash, login, expiry) VALUES(?,?,?)",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, token_hash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, login.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 3, expiry);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    token = raw_token;
    return true;
}

std::string AuthService::validate_token(const std::string& token) {
    std::string token_hash = Sha256::to_hex(Sha256::hash(token));
    long long now = (long long)time(nullptr);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "SELECT login FROM sessions WHERE token_hash=? AND expiry>?",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, token_hash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, now);
    std::string login;
    if (sqlite3_step(stmt) == SQLITE_ROW)
        login = (const char*)sqlite3_column_text(stmt, 0);
    sqlite3_finalize(stmt);
    return login;
}

void AuthService::logout(const std::string& token) {
    std::string token_hash = Sha256::to_hex(Sha256::hash(token));
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "DELETE FROM sessions WHERE token_hash=?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, token_hash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}