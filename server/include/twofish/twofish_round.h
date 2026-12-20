#pragma once
#include "../cipher_interfaces.h"
#include "twofish_tables.h"
#include "twofish_key_expander.h"
#include <vector>
#include <cstdint>

class TwofishRound : public IBlockCipherTransform {
public:
    TwofishRound(std::shared_ptr<TwofishKeyExpander> expander,
                 const uint32_t S[4], int k)
        : expander_(std::move(expander)), k_(k) {
        for (int i = 0; i < 4; ++i) S_[i] = S[i];
    }

    std::vector<uint8_t>
    transform(const std::vector<uint8_t>& block,
              const std::vector<uint8_t>& roundKey) const override;

private:
    std::shared_ptr<TwofishKeyExpander> expander_;
    uint32_t S_[4];
    int k_;
};