#include "../include/gcd_euclid.h"

BigInt gcd_euclid(BigInt a, BigInt b) {
    a = abs_big(a); b = abs_big(b);
    while (b != 0) {
        BigInt t = a % b;
        a = b;
        b = t;
    }
    return a;
}