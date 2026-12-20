#include "../include/twofish/twofish_round.h"
#include "../include/twofish/twofish.h"
#include <stdexcept>

std::vector<uint8_t>
TwofishRound::transform(const std::vector<uint8_t>& block,
                        const std::vector<uint8_t>& roundKey) const {
    if (block.size() != 16)
        throw std::invalid_argument("TwofishRound: block must be 16 bytes");
    if (roundKey.size() != 160)
        throw std::invalid_argument("TwofishRound: roundKey must be 160 bytes");

    uint32_t K[40];
    for (int i = 0; i < 40; ++i) {
        const uint8_t* p = &roundKey[i * 4];
        K[i] = uint32_t(p[0]) | (uint32_t(p[1]) << 8)
             | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
    }
    return Twofish::encryptBlockWithKey(block, K, S_, k_);
}