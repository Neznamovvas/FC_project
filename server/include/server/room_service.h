#pragma once
#include "storage.h"
#include "../dh/dh_params.h"
#include <string>
#include <vector>

struct RoomInfo {
    std::string id;
    std::string alice;
    std::string bob;
    std::string cipher;
    std::string mode;
    std::string padding;
    std::string p;
    std::string g;
    std::string state;
    std::string alice_pub;
    std::string bob_pub;
};

class RoomService {
public:
    explicit RoomService(Storage& storage) : storage_(storage) {}

    bool create_room(const std::string& alice,
                     const std::string& bob,
                     const std::string& cipher,
                     const std::string& mode,
                     const std::string& padding,
                     RoomInfo& out,
                     std::string& error);

    bool join_room(const std::string& room_id,
                   const std::string& user,
                   const std::string& public_key,
                   std::string& peer_public_key,
                   std::string& error);

    bool leave_room(const std::string& room_id,
                    const std::string& user,
                    std::string& error);

    bool get_peer_key(const std::string& room_id,
                      const std::string& user,
                      std::string& peer_public_key,
                      std::string& error);

    bool close_room(const std::string& room_id,
                    const std::string& user,
                    std::string& error);

    bool get_room(const std::string& room_id, RoomInfo& out);

    struct RoomBrief {
        std::string id;
        std::string peer;
        std::string cipher;
        std::string mode;
        std::string padding;
    };

    std::vector<RoomBrief> list_user_rooms(const std::string& user);

private:
    Storage& storage_;
};