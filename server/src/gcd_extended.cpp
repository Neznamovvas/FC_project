#include "../include/gcd_extended.h"

BezoutResult gcd_extended(BigInt a, BigInt b) {
    BigInt old_r = a, r = b;
    BigInt old_s = 1, s = 0;
    BigInt old_t = 0, t = 1;
    while (r != 0) {
        BigInt q = old_r / r;
        BigInt nr = old_r - q * r; old_r = r; r = nr;
        BigInt ns = old_s - q * s; old_s = s; s = ns;
        BigInt nt = old_t - q * t; old_t = t; t = nt;
    }
    BezoutResult res;
    res.g = old_r; res.x = old_s; res.y = old_t;
    if (res.g < 0) { res.g = -res.g; res.x = -res.x; res.y = -res.y; }
    return res;
}