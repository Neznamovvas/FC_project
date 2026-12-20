#pragma once
#include "../cipher_interfaces.h"
#include "twofish_tables.h"
#include "twofish_key_expander.h"
#include "twofish_round.h"
#include <vector>
#include <cstdint>
#include <memory>

class Twofish : public ISymmetricCipher {
public:
    Twofish();

    void setKey(const std::vector<uint8_t>& key) override;

    std::vector<uint8_t>
    encryptBlock(const std::vector<uint8_t>& block) const override;

    std::vector<uint8_t>
    decryptBlock(const std::vector<uint8_t>& block) const override;

    size_t blockSize() const { return 16; }

    static std::vector<uint8_t>
    encryptBlockWithKey(const std::vector<uint8_t>& block,
                        const uint32_t K[40],
                        const uint32_t S[4],
                        int k);

    static std::vector<uint8_t>
    decryptBlockWithKey(const std::vector<uint8_t>& block,
                        const uint32_t K[40],
                        const uint32_t S[4],
                        int k);

private:
    std::shared_ptr<TwofishKeyExpander> keyExpander_;
    uint32_t K_[40] = {0};
    uint32_t S_[4] = {0};
    int k_ = 0;
    bool keySet_ = false;
};