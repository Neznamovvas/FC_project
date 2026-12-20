#pragma once
#include <cstdint>
#include <string>
#include <vector>

class Sha256 {
public:
    static std::vector<uint8_t> hash(const std::vector<uint8_t>& data);
    static std::vector<uint8_t> hash(const std::string& data);
    static std::string to_hex(const std::vector<uint8_t>& digest);
};