#pragma once
#include "../cipher_interfaces.h"
#include "mars_tables.h"
#include <vector>
#include <cstdint>


class MarsKeyExpander : public IKeyExpander {
public:
    std::vector<std::vector<uint8_t>>
    expandKey(const std::vector<uint8_t>& key) const override;
};