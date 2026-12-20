#pragma once
#include "../bigint_utils.h"
#include <vector>
#include <cstdint>

struct DhParams {
    BigInt p;
    BigInt g;
};

class DhParamsGenerator {
public:
    DhParams generate(int bits,
                      bool safe_prime,
                      double min_probability = 0.999,
                      int test_type = 2) const;

    BigInt find_generator(const BigInt& p) const;
};