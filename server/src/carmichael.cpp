#include "../include/carmichael.h"
#include "../include/gcd_euclid.h"

static BigInt lcm_big(const BigInt& a, const BigInt& b) {
    return a / gcd_euclid(a, b) * b;
}

static BigInt carmichael_prime_power(const BigInt& p, int e) {
    if (p == 2) {
        if (e == 1) return 1;
        if (e == 2) return 2;
        return BigInt(1) << (e - 2);
    }
    BigInt v = 1;
    for (int i = 0; i < e - 1; ++i) v *= p;
    return v * (p - 1);
}

BigInt carmichael(const BigInt& n) {
    if (n <= 0) return 0;
    if (n == 1) return 1;
    auto factors = factorize(n);
    BigInt lambda = 1;
    for (auto& f : factors) {
        BigInt l = carmichael_prime_power(f.first, f.second);
        lambda = lcm_big(lambda, l);
    }
    return lambda;
}