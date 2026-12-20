#include "../include/server/room_service.h"
#include <random>
#include <sstream>

namespace {

std::string random_uuid() {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<uint32_t> d(0, 0xFFFFFFFF);
    std::ostringstream ss;
    for (int i = 0; i < 8; ++i)
        ss << std::hex << d(gen);
    return ss.str();
}

bool is_valid_cipher(const std::string& c) {
    return c == "MARS" || c == "Twofish";
}

bool is_valid_mode(const std::string& m) {
    return m == "ECB" || m == "CBC" || m == "PCBC" ||
           m == "CFB" || m == "OFB" || m == "CTR" ||
           m == "RandomDelta";
}

bool is_valid_padding(const std::string& p) {
    return p == "Zeros" || p == "ANSI_X923" ||
           p == "PKCS7" || p == "ISO_10126";
}

} // namespace

bool RoomService::create_room(const std::string& alice,
                              const std::string& bob,
                              const std::string& cipher,
                              const std::string& mode,
                              const std::string& padding,
                              RoomInfo& out,
                              std::string& error) {
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "SELECT status FROM contacts WHERE owner=? AND contact=?",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, alice.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, bob.c_str(), -1, SQLITE_TRANSIENT);
    bool accepted = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* st = (const char*)sqlite3_column_text(stmt, 0);
        accepted = (st && std::string(st) == "accepted");
    }
    sqlite3_finalize(stmt);
    if (!accepted) { error = "not a contact"; return false; }

    if (!is_valid_cipher(cipher)) {
        error = "unsupported cipher";
        return false;
    }
    if (!is_valid_mode(mode)) {
        error = "unsupported mode";
        return false;
    }
    if (!is_valid_padding(padding)) {
        error = "unsupported padding";
        return false;
    }

    DhParamsGenerator gen;
    DhParams params = gen.generate(64, true, 0.999, 2);

    RoomInfo r;
    r.id = random_uuid();
    r.alice = alice;
    r.bob = bob;
    r.cipher = cipher;
    r.mode = mode;
    r.padding = padding;
    r.p = params.p.convert_to<std::string>();
    r.g = params.g.convert_to<std::string>();
    r.state = "open";

    sqlite3_prepare_v2(storage_.db(),
        "INSERT INTO rooms(id, alice, bob, cipher, mode, padding, p, g, state) "
        "VALUES(?,?,?,?,?,?,?,?,?)",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, r.id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, r.alice.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, r.bob.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, r.cipher.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, r.mode.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, r.padding.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, r.p.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, r.g.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 9, r.state.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) { error = "insert room failed"; return false; }

    out = r;
    return true;
}

bool RoomService::join_room(const std::string& room_id,
                            const std::string& user,
                            const std::string& public_key,
                            std::string& peer_public_key,
                            std::string& error) {
    RoomInfo r;
    if (!get_room(room_id, r)) { error = "room not found"; return false; }

    if (r.state != "open") { error = "room is closed"; return false; }
    if (user != r.alice && user != r.bob) { error = "not a participant"; return false; }
    if (public_key.empty()) { error = "empty public key"; return false; }

    sqlite3_stmt* stmt = nullptr;
    if (user == r.alice) {
        sqlite3_prepare_v2(storage_.db(),
            "UPDATE rooms SET alice_pub=? WHERE id=?", -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, public_key.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, room_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        sqlite3_prepare_v2(storage_.db(),
            "SELECT bob_pub FROM rooms WHERE id=?", -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, room_id.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* p = (const char*)sqlite3_column_text(stmt, 0);
            peer_public_key = p ? p : "";
        }
        sqlite3_finalize(stmt);
    } else {
        sqlite3_prepare_v2(storage_.db(),
            "UPDATE rooms SET bob_pub=? WHERE id=?", -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, public_key.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, room_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        sqlite3_prepare_v2(storage_.db(),
            "SELECT alice_pub FROM rooms WHERE id=?", -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, room_id.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* p = (const char*)sqlite3_column_text(stmt, 0);
            peer_public_key = p ? p : "";
        }
        sqlite3_finalize(stmt);
    }
    return true;
}

bool RoomService::leave_room(const std::string& room_id,
                             const std::string& user,
                             std::string& error) {
    RoomInfo r;
    if (!get_room(room_id, r)) { error = "room not found"; return false; }
    if (r.state != "open") { error = "room is closed"; return false; }
    if (user != r.alice && user != r.bob) { error = "not a participant"; return false; }

    sqlite3_stmt* stmt = nullptr;
    if (user == r.alice) {
        sqlite3_prepare_v2(storage_.db(),
            "UPDATE rooms SET alice_pub=NULL WHERE id=?", -1, &stmt, nullptr);
    } else {
        sqlite3_prepare_v2(storage_.db(),
            "UPDATE rooms SET bob_pub=NULL WHERE id=?", -1, &stmt, nullptr);
    }
    sqlite3_bind_text(stmt, 1, room_id.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) { error = "leave failed"; return false; }

    // Если оба участника вышли — комната больше не активна.
    sqlite3_prepare_v2(storage_.db(),
        "SELECT alice_pub, bob_pub FROM rooms WHERE id=?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, room_id.c_str(), -1, SQLITE_TRANSIENT);
    bool both_null = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* a = (const char*)sqlite3_column_text(stmt, 0);
        const char* b = (const char*)sqlite3_column_text(stmt, 1);
        both_null = (!a || !*a) && (!b || !*b);
    }
    sqlite3_finalize(stmt);

    if (both_null) {
        sqlite3_prepare_v2(storage_.db(),
            "UPDATE rooms SET state='left' WHERE id=?", -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, room_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
    return true;
}

bool RoomService::get_peer_key(const std::string& room_id,
                               const std::string& user,
                               std::string& peer_public_key,
                               std::string& error) {
    RoomInfo r;
    if (!get_room(room_id, r)) { error = "room not found"; return false; }
    if (user != r.alice && user != r.bob) { error = "not a participant"; return false; }

    if (user == r.alice)
        peer_public_key = r.bob_pub;
    else
        peer_public_key = r.alice_pub;
    return true;
}

bool RoomService::close_room(const std::string& room_id,
                             const std::string& user,
                             std::string& error) {
    RoomInfo r;
    if (!get_room(room_id, r)) { error = "room not found"; return false; }
    if (user != r.alice && user != r.bob) { error = "not a participant"; return false; }
    if (r.state != "open") { error = "room is already closed"; return false; }

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "UPDATE rooms SET state='closed' WHERE id=?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, room_id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return true;
}

bool RoomService::get_room(const std::string& room_id, RoomInfo& out) {
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "SELECT id, alice, bob, cipher, mode, padding, p, g, state, alice_pub, bob_pub "
        "FROM rooms WHERE id=?", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, room_id.c_str(), -1, SQLITE_TRANSIENT);
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        auto col = [&](int i) -> std::string {
            const char* p = (const char*)sqlite3_column_text(stmt, i);
            return p ? std::string(p) : std::string();
        };
        out.id        = col(0);
        out.alice     = col(1);
        out.bob       = col(2);
        out.cipher    = col(3);
        out.mode      = col(4);
        out.padding   = col(5);
        out.p         = col(6);
        out.g         = col(7);
        out.state     = col(8);
        out.alice_pub = col(9);
        out.bob_pub   = col(10);
        found = true;
    }
    sqlite3_finalize(stmt);
    return found;
}

std::vector<RoomService::RoomBrief>
RoomService::list_user_rooms(const std::string& user) {
    std::vector<RoomBrief> result;
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(storage_.db(),
        "SELECT id, alice, bob, cipher, mode, padding FROM rooms "
        "WHERE (alice=? OR bob=?) AND state='open'",
        -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, user.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, user.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        auto col = [&](int i) -> std::string {
            const char* p = (const char*)sqlite3_column_text(stmt, i);
            return p ? std::string(p) : std::string();
        };
        RoomBrief b;
        b.id = col(0);
        std::string alice = col(1), bob = col(2);
        b.peer = (alice == user) ? bob : alice;
        b.cipher = col(3);
        b.mode = col(4);
        b.padding = col(5);
        result.push_back(std::move(b));
    }
    sqlite3_finalize(stmt);
    return result;
}