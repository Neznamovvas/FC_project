#include "../include/dh/dh_params.h"
#include "../include/service.h"
#include "../include/fermat_test.h"
#include "../include/solovay_strassen_test.h"
#include "../include/miller_rabin_test.h"
#include <memory>
#include <random>
#include <stdexcept>

namespace {

std::unique_ptr<PrimalityTest> make_test(CryptoService& svc, int type) {
    switch (type) {
        case 0: return std::make_unique<FermatTest>(svc);
        case 1: return std::make_unique<SolovayStrassenTest>(svc);
        case 2: return std::make_unique<MillerRabinTest>(svc);
        default: return std::make_unique<MillerRabinTest>(svc);
    }
}

BigInt random_odd_with_top_bit(int bits) {
    static thread_local std::mt19937_64 gen{std::random_device{}()};
    BigInt result = 0;
    int remaining = bits;
    BigInt scale = 1;
    while (remaining > 0) {
        uint64_t chunk = gen();
        int take = (remaining >= 64) ? 64 : remaining;
        if (take < 64) chunk &= ((1ULL << take) - 1);
        result += BigInt(chunk) * scale;
        scale <<= take;
        remaining -= take;
    }
    result |= (BigInt(1) << (bits - 1));
    result |= 1;
    return result;
}

} 

BigInt DhParamsGenerator::find_generator(const BigInt& p) const {
    
    CryptoService svc;
    BigInt p_minus_1 = p - 1;

    
    auto factors = factorize(p_minus_1);
    std::vector<BigInt> primes;
    for (auto& f : factors) primes.push_back(f.first);

    for (BigInt g = 2; g < p; ++g) {
        bool ok = true;
        for (const BigInt& q : primes) {
            BigInt exp = p_minus_1 / q;
            if (svc.pow_mod(g, exp, p) == 1) { ok = false; break; }
        }
        if (ok) return g;
    }
    throw std::runtime_error("DhParamsGenerator: cannot find generator");
}

DhParams DhParamsGenerator::generate(int bits,
                                     bool safe_prime,
                                     double min_probability,
                                     int test_type) const {
    if (bits < 16)
        throw std::invalid_argument("DhParamsGenerator: bits must be >= 16");
    if (min_probability < 0.5 || min_probability >= 1.0)
        throw std::invalid_argument("min_probability must be in [0.5, 1)");

    CryptoService svc;
    auto tester = make_test(svc, test_type);

    if (!safe_prime) {
        
        while (true) {
            BigInt p = random_odd_with_top_bit(bits);
            if (tester->test(p, min_probability) == PrimalityResult::ProbablyPrime) {
                BigInt g = find_generator(p);
                return {p, g};
            }
        }
    } else {
        
        
        while (true) {
            BigInt q = random_odd_with_top_bit(bits - 1);
            if (tester->test(q, min_probability) != PrimalityResult::ProbablyPrime)
                continue;
            BigInt p = 2 * q + 1;
            
            int pb = 0;
            BigInt tmp = p;
            while (tmp > 0) { tmp >>= 1; ++pb; }
            if (pb < bits) continue;
            if (tester->test(p, min_probability) != PrimalityResult::ProbablyPrime)
                continue;
            BigInt g = find_generator(p);
            return {p, g};
        }
    }
}