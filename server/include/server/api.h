#pragma once
#include <boost/beast/http.hpp>
#include <string>
#include <tuple>

#include "auth_service.h"
#include "contact_service.h"
#include "room_service.h"
#include "message_service.h"

class ApiHandler {
public:
    ApiHandler(AuthService& auth,
               ContactService& contacts,
               RoomService& rooms,
               MessageService& messages)
        : auth_(auth), contacts_(contacts), rooms_(rooms), messages_(messages) {}

    std::tuple<boost::beast::http::status, std::string, std::string>
    handle(boost::beast::http::verb method,
           const std::string& target,
           const std::string& body);

private:
    AuthService& auth_;
    ContactService& contacts_;
    RoomService& rooms_;
    MessageService& messages_;

    std::string extract_token(const std::string& body, const std::string& target);

    std::string authenticate(const std::string& body, const std::string& target);
};