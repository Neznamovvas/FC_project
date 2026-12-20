#pragma once
#include "../cipher_interfaces.h"
#include "mars_tables.h"
#include <vector>
#include <cstdint>


class MarsRound : public IBlockCipherTransform {
public:
    std::vector<uint8_t>
    transform(const std::vector<uint8_t>& block,
              const std::vector<uint8_t>& roundKey) const override;
};