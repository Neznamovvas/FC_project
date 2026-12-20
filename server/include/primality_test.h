#pragma once
#include "bigint_utils.h"
#include <stdexcept>
#include <cmath>

enum class PrimalityResult { Composite, ProbablyPrime };

class PrimalityTest {
public:
    virtual ~PrimalityTest() = default;

    PrimalityResult test(const BigInt& n, double min_probability) const {
        if (min_probability < 0.5 || min_probability >= 1.0)
            throw std::invalid_argument("min_probability must be in [0.5, 1)");

        if (n < 2)          return PrimalityResult::Composite;
        if (n == 2 || n == 3) return PrimalityResult::ProbablyPrime;
        if (n % 2 == 0)     return PrimalityResult::Composite;

        int rounds = required_rounds(min_probability);

        for (int i = 0; i < rounds; ++i) {
            if (single_round(n) == PrimalityResult::Composite)
                return PrimalityResult::Composite;
        }
        return PrimalityResult::ProbablyPrime;
    }

protected:
    virtual PrimalityResult single_round(const BigInt& n) const = 0;

    virtual double error_probability_per_round() const = 0;

    virtual const char* name() const = 0;

private:
    int required_rounds(double min_probability) const {
        double per = error_probability_per_round();
        if (per <= 0.0 || per >= 1.0)
            throw std::logic_error("invalid per-round error probability");
        double target = 1.0 - min_probability;
        if (target <= 0.0) return 1;
        double k = std::log(target) / std::log(per);
        int rounds = (int)std::ceil(k);
        return rounds < 1 ? 1 : rounds;
    }
};