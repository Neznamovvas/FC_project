#pragma once
#include "../cipher_interfaces.h"
#include "mars_tables.h"
#include "mars_key_expander.h"
#include "mars_round.h"
#include <vector>
#include <cstdint>
#include <memory>

class Mars : public ISymmetricCipher {
public:
    Mars();

    void setKey(const std::vector<uint8_t>& key) override;

    std::vector<uint8_t>
    encryptBlock(const std::vector<uint8_t>& block) const override;

    std::vector<uint8_t>
    decryptBlock(const std::vector<uint8_t>& block) const override;

    size_t blockSize() const { return 16; }

    static std::vector<uint8_t>
    encryptBlockWithKey(const std::vector<uint8_t>& block,
                        const uint32_t K[40]);

private:
    std::shared_ptr<MarsKeyExpander> keyExpander_;
    uint32_t K_[40] = {0};
    bool keySet_ = false;
};