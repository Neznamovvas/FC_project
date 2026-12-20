#include "../include/gcd_binary.h"

BigInt gcd_binary(BigInt a, BigInt b) {
    a = abs_big(a); b = abs_big(b);
    if (a == 0) return b;
    if (b == 0) return a;
    int shift = 0;
    while (((a & 1) == 0) && ((b & 1) == 0)) { a >>= 1; b >>= 1; ++shift; }
    while ((a & 1) == 0) a >>= 1;
    do {
        while ((b & 1) == 0) b >>= 1;
        if (a > b) std::swap(a, b);
        b -= a;
    } while (b != 0);
    return a << shift;
}