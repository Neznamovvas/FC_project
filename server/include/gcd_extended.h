#pragma once
#include "bigint_utils.h"

struct BezoutResult {
    BigInt g;
    BigInt x;
    BigInt y;
};

BezoutResult gcd_extended(BigInt a, BigInt b);