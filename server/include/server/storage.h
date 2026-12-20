#pragma once
extern "C" {
#include "../third_party/sqlite3/sqlite3.h"
}
#include <string>
#include <stdexcept>

class Storage {
public:
    explicit Storage(const std::string& db_path);
    ~Storage();

    sqlite3* db() { return db_; }

private:
    sqlite3* db_ = nullptr;
    void init_schema();
};