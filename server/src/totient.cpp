#include "../include/totient.h"
#include "../include/gcd_euclid.h"
#include <cmath>

BigInt totient_by_definition(const BigInt& n) {
    if (n <= 0) return 0;
    BigInt count = 0;
    for (BigInt k = 1; k <= n; ++k)
        if (gcd_euclid(k, n) == 1) ++count;
    return count;
}

BigInt totient_by_factorization(const BigInt& n) {
    if (n <= 0) return 0;
    if (n == 1) return 1;
    auto factors = factorize(n);
    BigInt phi = n;
    for (auto& f : factors) {
        const BigInt& p = f.first;
        phi = phi / p * (p - 1);
    }
    return phi;
}

BigInt totient_by_dft(const BigInt& n) {
    if (n <= 0) return 0;
    const double PI = 3.14159265358979323846;
    long double sum = 0.0L;
    for (BigInt k = 1; k <= n; ++k) {
        long double kd = k.convert_to<long double>();
        long double nd = n.convert_to<long double>();
        long double g  = gcd_euclid(k, n).convert_to<long double>();
        sum += g * std::cos(2.0L * PI * kd / nd);
    }
    BigInt rounded = (BigInt)(std::llround((double)sum));
    return rounded;
}