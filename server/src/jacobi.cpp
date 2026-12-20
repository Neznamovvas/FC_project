#include "../include/jacobi.h"

int jacobi(const BigInt& a_in, const BigInt& n_in) {
    BigInt a = a_in, n = n_in;
    if (n <= 0 || n % 2 == 0) return 0;
    a = mod_norm(a, n);
    int result = 1;
    while (a != 0) {
        while (a % 2 == 0) {
            a /= 2;
            BigInt n_mod8 = n % 8;
            if (n_mod8 == 3 || n_mod8 == 5) result = -result;
        }
        std::swap(a, n);
        if ((a % 4 == 3) && (n % 4 == 3)) result = -result;
        a = a % n;
    }
    return (n == 1) ? result : 0;
}