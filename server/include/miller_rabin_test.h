#pragma once
#include "primality_test.h"
#include "service.h"
#include <random>

class MillerRabinTest : public PrimalityTest {
public:
    explicit MillerRabinTest(CryptoService& svc) : svc_(svc) {}

protected:
    PrimalityResult single_round(const BigInt& n) const override {
        BigInt u = n - 1;
        int t = 0;
        while (u % 2 == 0) { u /= 2; ++t; }

        BigInt a = random_in_range(2, n - 2);
        BigInt x = svc_.pow_mod(a, u, n);

        if (x == 1 || x == n - 1)
            return PrimalityResult::ProbablyPrime;

        for (int i = 0; i < t - 1; ++i) {
            x = (x * x) % n;
            if (x == n - 1)
                return PrimalityResult::ProbablyPrime;
        }
        return PrimalityResult::Composite;
    }

    double error_probability_per_round() const override { return 0.25; }
    const char* name() const override { return "Miller-Rabin"; }

private:
    CryptoService& svc_;

    BigInt random_in_range(const BigInt& lo, const BigInt& hi) const {
        static thread_local std::mt19937_64 gen{std::random_device{}()};
        BigInt range = hi - lo + 1;
        BigInt offset = 0, scale = 1;
        BigInt tmp = range;
        while (tmp > 0) {
            offset += BigInt(gen()) * scale;
            scale <<= 64;
            tmp >>= 64;
        }
        return lo + (offset % range);
    }
};