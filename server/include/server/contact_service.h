#pragma once
#include "storage.h"
#include <string>
#include <vector>

struct ContactEntry {
    std::string login;
    std::string status;
    std::string direction;
};

class ContactService {
public:
    explicit ContactService(Storage& storage) : storage_(storage) {}

    bool request_contact(const std::string& owner, const std::string& contact,
                         std::string& error);
    bool accept_contact(const std::string& owner, const std::string& contact,
                        std::string& error);
    bool reject_contact(const std::string& owner, const std::string& contact,
                        std::string& error);
    bool delete_contact(const std::string& owner, const std::string& contact,
                        std::string& error);
    std::vector<ContactEntry> list_contacts(const std::string& owner);

private:
    Storage& storage_;
};