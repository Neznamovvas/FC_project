#pragma once
#include "../cipher_interfaces.h"
#include "twofish_tables.h"
#include <vector>
#include <cstdint>
#include <array>

class TwofishKeyExpander : public IKeyExpander {
public:
    TwofishKeyExpander() = default;

    std::vector<std::vector<uint8_t>>
    expandKey(const std::vector<uint8_t>& key) const override;

    const uint32_t* getS() const { return S_; }
    int getK() const { return k_; }

private:
    mutable uint32_t S_[4] = {0};
    mutable int k_ = 0;
};