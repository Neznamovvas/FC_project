#include "../include/mod_pow.h"

BigInt mod_pow(BigInt base, BigInt exp, const BigInt& m) {
    if (m == 1) return 0;
    BigInt result = BigInt(1) % m;
    base = mod_norm(base, m);
    while (exp > 0) {
        if ((exp & 1) != 0) result = (result * base) % m;
        base = (base * base) % m;
        exp >>= 1;
    }
    return result;
}