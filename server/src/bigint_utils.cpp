#include "../include/bigint_utils.h"
#include <cmath>

BigInt abs_big(const BigInt& a) { return a < 0 ? -a : a; }

int sign_big(const BigInt& a) { return (a > 0) - (a < 0); }

BigInt isqrt(const BigInt& n) {
    if (n <= 0) return 0;
    BigInt x = n, y = (x + 1) / 2;
    while (y < x) { x = y; y = (x + n / x) / 2; }
    return x;
}

bool is_prime(const BigInt& n) {
    if (n < 2) return false;
    if (n == 2) return true;
    if (n % 2 == 0) return false;
    BigInt limit = isqrt(n);
    for (BigInt d = 3; d <= limit; d += 2)
        if (n % d == 0) return false;
    return true;
}

std::vector<std::pair<BigInt,int>> factorize(const BigInt& n_in) {
    BigInt n = abs_big(n_in);
    std::vector<std::pair<BigInt,int>> res;
    if (n < 2) return res;
    if (n % 2 == 0) {
        int e = 0;
        while (n % 2 == 0) { n /= 2; ++e; }
        res.push_back({BigInt(2), e});
    }
    for (BigInt p = 3; p * p <= n; p += 2) {
        if (n % p == 0) {
            int e = 0;
            while (n % p == 0) { n /= p; ++e; }
            res.push_back({p, e});
        }
    }
    if (n > 1) res.push_back({n, 1});
    return res;
}

BigInt mod_norm(const BigInt& a, const BigInt& m) {
    BigInt r = a % m;
    if (r < 0) r += m;
    return r;
}