#include "include/server/storage.h"
#include "include/server/auth_service.h"
#include "include/server/contact_service.h"
#include "include/server/room_service.h"
#include "include/server/message_service.h"
#include "include/server/rabbitmq_broker_client.h"
#include "include/server/http_server.h"
#include "include/server/api.h"
#include "include/server/di_container.h"

#include <boost/asio.hpp>
#include <iostream>
#include <memory>
#include <thread>

int main() {
    try {
        DiContainer di;

        auto storage = std::make_shared<Storage>("server.db");
        di.register_instance("storage", storage);

        auto auth = std::make_shared<AuthService>(*storage);
        di.register_instance("auth", auth);

        auto contacts = std::make_shared<ContactService>(*storage);
        di.register_instance("contacts", contacts);

        auto rooms = std::make_shared<RoomService>(*storage);
        di.register_instance("rooms", rooms);

        auto broker = std::make_shared<RabbitMqBrokerClient>(
            "localhost", 5672, "admin", "admin123", "/");
        di.register_instance("broker", broker);

        auto messages = std::make_shared<MessageService>(*rooms, *broker);
        di.register_instance("messages", messages);

        net::io_context ioc{1};
        tcp::endpoint endpoint{net::ip::make_address("0.0.0.0"), 8080};

        ApiHandler api(*auth, *contacts, *rooms, *messages);
        HttpHandler handler = [&api](http::verb m, const std::string& t, const std::string& b) {
            return api.handle(m, t, b);
        };

        HttpServer server(ioc, endpoint, handler);
        server.run();

        std::cout << "Server listening on 0.0.0.0:8080\n";
        std::cout << "Press Ctrl+C to stop\n";

        ioc.run();
    }
    catch (const std::exception& e) {
        std::cerr << "FATAL: " << e.what() << "\n";
        return 1;
    }
    return 0;
}