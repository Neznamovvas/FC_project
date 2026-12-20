#pragma once
#include <boost/multiprecision/cpp_int.hpp>
#include <vector>
#include <utility>

using boost::multiprecision::cpp_int;

using BigInt = cpp_int;

BigInt abs_big(const BigInt& a);

int sign_big(const BigInt& a);

std::vector<std::pair<BigInt,int>> factorize(const BigInt& n);

bool is_prime(const BigInt& n);

BigInt mod_norm(const BigInt& a, const BigInt& m);

BigInt isqrt(const BigInt& n);