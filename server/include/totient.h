#pragma once
#include "bigint_utils.h"

BigInt totient_by_definition(const BigInt& n);
BigInt totient_by_factorization(const BigInt& n);
BigInt totient_by_dft(const BigInt& n);