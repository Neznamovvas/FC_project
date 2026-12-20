#pragma once
#include "server/storage.h"
#include <string>

class AuthService {
public:
    explicit AuthService(Storage& storage) : storage_(storage) {}

    bool register_user(const std::string& login,
                       const std::string& password,
                       std::string& error);

    bool login_user(const std::string& login,
                    const std::string& password,
                    std::string& token,
                    std::string& error);

    std::string validate_token(const std::string& token);

    void logout(const std::string& token);

private:
    Storage& storage_;
};