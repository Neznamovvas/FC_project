#include "../include/server/message_service.h"

bool MessageService::send(const std::string& room_id,
                          const std::string& user,
                          const std::string& ciphertext,
                          std::string& error) {
    RoomInfo r;
    if (!rooms_.get_room(room_id, r)) { error = "room not found"; return false; }
    if (r.state != "open") { error = "room is closed"; return false; }
    if (user != r.alice && user != r.bob) { error = "not a participant"; return false; }

    const std::string recipient = (user == r.alice) ? r.bob : r.alice;
    const std::string topic = "user." + recipient;

    if (!broker_.publish(topic, ciphertext)) {
        error = "broker publish failed";
        return false;
    }
    return true;
}

bool MessageService::receive(const std::string& room_id,
                             const std::string& user,
                             std::vector<std::string>& out,
                             std::string& error) {
    RoomInfo r;
    if (!rooms_.get_room(room_id, r)) { error = "room not found"; return false; }
    if (user != r.alice && user != r.bob) { error = "not a participant"; return false; }
    if (r.state != "open") { error = "room is closed"; return false; }
    const std::string topic = "user." + user;
    out = broker_.consume_all(topic);
    return true;
}