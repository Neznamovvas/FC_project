#include "../include/legendre.h"


int legendre(const BigInt& a_in, const BigInt& p) {
    if (p <= 2 || p % 2 == 0) return 0;
    BigInt a = mod_norm(a_in, p);
    if (a == 0) return 0;
    BigInt e = (p - 1) / 2;
    BigInt r = 1 % p, base = a;
    while (e > 0) {
        if ((e & 1) != 0) r = (r * base) % p;
        base = (base * base) % p;
        e >>= 1;
    }
    if (r == 1) return 1;
    if (r == p - 1) return -1;
    return 0;
}