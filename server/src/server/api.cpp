#include "../include/server/api.h"
#include <nlohmann/json.hpp>
#include <sstream>
#include <algorithm>

using json = nlohmann::json;

namespace {

std::string get_query_param(const std::string& target, const std::string& key) {
    auto qpos = target.find('?');
    if (qpos == std::string::npos) return "";
    std::string query = target.substr(qpos + 1);
    std::istringstream ss(query);
    std::string item;
    while (std::getline(ss, item, '&')) {
        auto eq = item.find('=');
        if (eq == std::string::npos) continue;
        if (item.substr(0, eq) == key)
            return item.substr(eq + 1);
    }
    return "";
}

std::string path_of(const std::string& target) {
    auto qpos = target.find('?');
    return (qpos == std::string::npos) ? target : target.substr(0, qpos);
}

std::tuple<boost::beast::http::status, std::string, std::string>
json_response(boost::beast::http::status st, const json& j) {
    return {st, "application/json", j.dump()};
}

std::tuple<boost::beast::http::status, std::string, std::string>
error_response(boost::beast::http::status st, const std::string& msg) {
    return json_response(st, {{"error", msg}});
}

bool ends_with(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

} // namespace

std::string ApiHandler::extract_token(const std::string& body, const std::string& target) {
    std::string t = get_query_param(target, "token");
    if (!t.empty()) return t;
    try {
        auto j = json::parse(body);
        if (j.contains("token") && j["token"].is_string())
            return j["token"].get<std::string>();
    } catch (...) {}
    return "";
}

std::string ApiHandler::authenticate(const std::string& body, const std::string& target) {
    std::string token = extract_token(body, target);
    if (token.empty()) return "";
    return auth_.validate_token(token);
}

std::tuple<boost::beast::http::status, std::string, std::string>
ApiHandler::handle(boost::beast::http::verb method,
                   const std::string& target,
                   const std::string& body) {
    using namespace boost::beast::http;
    std::string path = path_of(target);

    // ---------- /api/register ----------
    if (path == "/api/register" && method == verb::post) {
        try {
            auto j = json::parse(body);
            std::string login = j.value("login", "");
            std::string password = j.value("password", "");
            std::string err;
            if (!auth_.register_user(login, password, err))
                return error_response(status::conflict, err);
            return json_response(status::ok, {{"status", "ok"}});
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    // ---------- /api/login ----------
    if (path == "/api/login" && method == verb::post) {
        try {
            auto j = json::parse(body);
            std::string login = j.value("login", "");
            std::string password = j.value("password", "");
            std::string token, err;
            if (!auth_.login_user(login, password, token, err))
                return error_response(status::unauthorized, err);
            return json_response(status::ok, {{"token", token}});
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    // ---------- /api/logout ----------
    if (path == "/api/logout" && method == verb::post) {
        std::string token = extract_token(body, target);
        if (!token.empty()) auth_.logout(token);
        return json_response(status::ok, {{"status", "ok"}});
    }

    // ---------- /api/contacts ----------
    if (path == "/api/contacts" && method == verb::get) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        auto list = contacts_.list_contacts(login);
        json arr = json::array();
        for (auto& c : list) {
            arr.push_back({
                {"login", c.login},
                {"status", c.status},
                {"direction", c.direction}
            });
        }
        return json_response(status::ok, {{"contacts", arr}});
    }

    if (path == "/api/contacts/request" && method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        try {
            auto j = json::parse(body);
            std::string to = j.value("to", "");
            std::string err;
            if (!contacts_.request_contact(login, to, err))
                return error_response(status::bad_request, err);
            return json_response(status::ok, {{"status", "ok"}});
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    if (path == "/api/contacts/accept" && method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        try {
            auto j = json::parse(body);
            std::string from = j.value("from", "");
            std::string err;
            if (!contacts_.accept_contact(login, from, err))
                return error_response(status::bad_request, err);
            return json_response(status::ok, {{"status", "ok"}});
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    if (path == "/api/contacts/reject" && method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        try {
            auto j = json::parse(body);
            std::string from = j.value("from", "");
            std::string err;
            if (!contacts_.reject_contact(login, from, err))
                return error_response(status::bad_request, err);
            return json_response(status::ok, {{"status", "ok"}});
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    // DELETE /api/contacts/{login}
    if (path.rfind("/api/contacts/", 0) == 0 && method == verb::delete_) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        std::string contact = path.substr(std::string("/api/contacts/").size());
        std::string err;
        if (!contacts_.delete_contact(login, contact, err))
            return error_response(status::bad_request, err);
        return json_response(status::ok, {{"status", "ok"}});
    }

    // ---------- /api/rooms ----------
    // Точный маршрут: POST /api/rooms — создание.
    if (path == "/api/rooms" && method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        try {
            auto j = json::parse(body);
            std::string peer = j.value("peer", "");
            std::string cipher = j.value("cipher", "MARS");
            std::string mode = j.value("mode", "CBC");
            std::string padding = j.value("padding", "PKCS7");
            RoomInfo r;
            std::string err;
            if (!rooms_.create_room(login, peer, cipher, mode, padding, r, err))
                return error_response(status::bad_request, err);
            return json_response(status::ok, {
                {"room_id", r.id},
                {"cipher", r.cipher},
                {"mode", r.mode},
                {"padding", r.padding},
                {"p", r.p},
                {"g", r.g}
            });
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    // Точный маршрут: GET /api/rooms — список.
    if (path == "/api/rooms" && method == verb::get) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        auto list = rooms_.list_user_rooms(login);
        json arr = json::array();
        for (auto& r : list) {
            RoomInfo info;
            std::string p, g;
            if (rooms_.get_room(r.id, info)) {
                p = info.p;
                g = info.g;
            }
            arr.push_back({
                {"room_id", r.id},
                {"peer", r.peer},
                {"cipher", r.cipher},
                {"mode", r.mode},
                {"padding", r.padding},
                {"p", p},
                {"g", g}
            });
        }
        return json_response(status::ok, {{"rooms", arr}});
    }

    // ---------- /api/rooms/{id}/... (подмаршруты) ----------

    // POST /api/rooms/{id}/join
    if (path.rfind("/api/rooms/", 0) == 0 &&
        ends_with(path, "/join") &&
        method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        const std::string prefix = "/api/rooms/";
        std::string room_id = path.substr(prefix.size(),
            path.size() - prefix.size() - std::string("/join").size());
        try {
            auto j = json::parse(body);
            std::string pub = j.value("public_key", "");
            std::string peer_pub, err;
            if (!rooms_.join_room(room_id, login, pub, peer_pub, err))
                return error_response(status::bad_request, err);
            RoomInfo info;
            rooms_.get_room(room_id, info);
            return json_response(status::ok, {
                {"peer_public_key", peer_pub},
                {"cipher", info.cipher},
                {"mode", info.mode},
                {"padding", info.padding},
                {"p", info.p},
                {"g", info.g}
            });
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    // POST /api/rooms/{id}/leave
    if (path.rfind("/api/rooms/", 0) == 0 &&
        ends_with(path, "/leave") &&
        method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        const std::string prefix = "/api/rooms/";
        std::string room_id = path.substr(prefix.size(),
            path.size() - prefix.size() - std::string("/leave").size());
        std::string err;
        if (!rooms_.leave_room(room_id, login, err))
            return error_response(status::bad_request, err);
        return json_response(status::ok, {{"status", "ok"}});
    }

    // GET /api/rooms/{id}/peer_key
    if (path.rfind("/api/rooms/", 0) == 0 &&
        ends_with(path, "/peer_key") &&
        method == verb::get) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        const std::string prefix = "/api/rooms/";
        std::string room_id = path.substr(prefix.size(),
            path.size() - prefix.size() - std::string("/peer_key").size());
        std::string peer_pub, err;
        if (!rooms_.get_peer_key(room_id, login, peer_pub, err))
            return error_response(status::bad_request, err);
        return json_response(status::ok, {{"peer_public_key", peer_pub}});
    }

    // POST /api/rooms/{id}/close
    if (path.rfind("/api/rooms/", 0) == 0 &&
        ends_with(path, "/close") &&
        method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        const std::string prefix = "/api/rooms/";
        std::string room_id = path.substr(prefix.size(),
            path.size() - prefix.size() - std::string("/close").size());
        std::string err;
        if (!rooms_.close_room(room_id, login, err))
            return error_response(status::bad_request, err);
        return json_response(status::ok, {{"status", "ok"}});
    }

    // POST /api/rooms/{id}/send
    if (path.rfind("/api/rooms/", 0) == 0 &&
        ends_with(path, "/send") &&
        method == verb::post) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        const std::string prefix = "/api/rooms/";
        std::string room_id = path.substr(prefix.size(),
            path.size() - prefix.size() - std::string("/send").size());
        try {
            auto j = json::parse(body);
            std::string ct = j.value("ciphertext", "");
            std::string err;
            if (!messages_.send(room_id, login, ct, err))
                return error_response(status::bad_request, err);
            return json_response(status::ok, {{"status", "queued"}});
        } catch (const std::exception& e) {
            return error_response(status::bad_request, e.what());
        }
    }

    // GET /api/rooms/{id}/receive
    if (path.rfind("/api/rooms/", 0) == 0 &&
        ends_with(path, "/receive") &&
        method == verb::get) {
        std::string login = authenticate(body, target);
        if (login.empty()) return error_response(status::unauthorized, "unauthorized");
        const std::string prefix = "/api/rooms/";
        std::string room_id = path.substr(prefix.size(),
            path.size() - prefix.size() - std::string("/receive").size());
        std::vector<std::string> msgs;
        std::string err;
        if (!messages_.receive(room_id, login, msgs, err))
            return error_response(status::bad_request, err);
        json arr = json::array();
        for (auto& m : msgs) arr.push_back({{"ciphertext", m}});
        return json_response(status::ok, {{"messages", arr}});
    }

    // GET /api/rooms/{id} — параметры комнаты.
    if (path.rfind("/api/rooms/", 0) == 0 && method == verb::get) {
        const std::string prefix = "/api/rooms/";
        std::string room_id = path.substr(prefix.size());
        if (!room_id.empty() && room_id.find('/') == std::string::npos) {
            std::string login = authenticate(body, target);
            if (login.empty()) return error_response(status::unauthorized, "unauthorized");
            RoomInfo info;
            if (!rooms_.get_room(room_id, info))
                return error_response(status::not_found, "room not found");
            if (login != info.alice && login != info.bob)
                return error_response(status::forbidden, "not a participant");
            return json_response(status::ok, {
                {"room_id", info.id},
                {"alice", info.alice},
                {"bob", info.bob},
                {"cipher", info.cipher},
                {"mode", info.mode},
                {"padding", info.padding},
                {"p", info.p},
                {"g", info.g},
                {"state", info.state},
                {"alice_pub", info.alice_pub},
                {"bob_pub", info.bob_pub}
            });
        }
    }

    return error_response(status::not_found, "not found");
}