#pragma once
#include "primality_test.h"
#include "service.h"
#include <random>

class FermatTest : public PrimalityTest {
public:
    explicit FermatTest(CryptoService& svc) : svc_(svc) {}

protected:
    PrimalityResult single_round(const BigInt& n) const override {
        BigInt a = random_in_range(2, n - 2);
        if (svc_.gcd(a, n) != 1)
            return PrimalityResult::Composite;
        BigInt r = svc_.pow_mod(a, n - 1, n);
        return (r == 1) ? PrimalityResult::ProbablyPrime
                        : PrimalityResult::Composite;
    }

    double error_probability_per_round() const override { return 0.5; }
    const char* name() const override { return "Fermat"; }

private:
    CryptoService& svc_;

    BigInt random_in_range(const BigInt& lo, const BigInt& hi) const {
        static thread_local std::mt19937_64 gen{std::random_device{}()};
        BigInt range = hi - lo + 1;
        BigInt offset = 0, scale = 1;
        BigInt tmp = range;
        while (tmp > 0) {
            uint64_t chunk = gen();
            offset += BigInt(chunk) * scale;
            scale <<= 64;
            tmp >>= 64;
        }
        return lo + (offset % range);
    }
};