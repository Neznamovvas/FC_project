#pragma once
#include "primality_test.h"
#include "service.h"
#include <random>

class SolovayStrassenTest : public PrimalityTest {
public:
    explicit SolovayStrassenTest(CryptoService& svc) : svc_(svc) {}

protected:
    PrimalityResult single_round(const BigInt& n) const override {
        BigInt a = random_in_range(2, n - 1);
        if (svc_.gcd(a, n) != 1)
            return PrimalityResult::Composite;

        BigInt exp = (n - 1) / 2;
        BigInt ls1 = svc_.pow_mod(a, exp, n);
        int jac = svc_.jacobi_symbol(a, n);
        BigInt ls2 = mod_norm(BigInt(jac), n);

        return (ls1 == ls2) ? PrimalityResult::ProbablyPrime
                            : PrimalityResult::Composite;
    }

    double error_probability_per_round() const override { return 0.5; }
    const char* name() const override { return "Solovay-Strassen"; }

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