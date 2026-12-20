#pragma once
#include "broker_client.h"
#include "room_service.h"
#include <string>
#include <vector>

class MessageService {
public:
    MessageService(RoomService& rooms, BrokerClient& broker)
        : rooms_(rooms), broker_(broker) {}

    bool send(const std::string& room_id,
              const std::string& user,
              const std::string& ciphertext,
              std::string& error);

    bool receive(const std::string& room_id,
                 const std::string& user,
                 std::vector<std::string>& out,
                 std::string& error);

private:
    RoomService& rooms_;
    BrokerClient& broker_;
};