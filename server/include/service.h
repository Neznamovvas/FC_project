#pragma once
#include "bigint_utils.h"
#include "legendre.h"
#include "jacobi.h"
#include "gcd_euclid.h"
#include "gcd_extended.h"
#include "gcd_binary.h"
#include "mod_pow.h"
#include "totient.h"
#include "carmichael.h"

class CryptoService {
public:
    int legendre_symbol(const BigInt& a, const BigInt& p) const { return legendre(a, p); }
    int jacobi_symbol(const BigInt& a, const BigInt& n) const { return jacobi(a, n); }
    BigInt gcd(const BigInt& a, const BigInt& b) const { return gcd_euclid(a, b); }
    BezoutResult gcd_bezout(const BigInt& a, const BigInt& b) const { return gcd_extended(a, b); }
    BigInt gcd_binary(const BigInt& a, const BigInt& b) const { return ::gcd_binary(a, b); }
    BigInt pow_mod(const BigInt& base, const BigInt& exp, const BigInt& m) const { return mod_pow(base, exp, m); }
    BigInt euler_phi_definition(const BigInt& n) const { return totient_by_definition(n); }
    BigInt euler_phi_factorization(const BigInt& n) const { return totient_by_factorization(n); }
    BigInt euler_phi_dft(const BigInt& n) const { return totient_by_dft(n); }
    BigInt carmichael_lambda(const BigInt& n) const { return carmichael(n); }
};