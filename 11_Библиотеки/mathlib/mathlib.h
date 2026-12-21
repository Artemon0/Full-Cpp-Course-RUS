/*
 * ============================================================================
 * Раздел 11: Библиотеки — статическая mathlib
 * ============================================================================
 * mathlib компилируется в статический архив (.a / .lib) и целиком
 * «вклеивается» в исполняемый файл на этапе линковки.
 * ============================================================================
 */

#pragma once

#include <cstdint>
#include <vector>

namespace mathlib {

std::int64_t add(std::int64_t a, std::int64_t b);
std::int64_t multiply(std::int64_t a, std::int64_t b);
std::int64_t factorial(int n);
std::int64_t gcd(std::int64_t a, std::int64_t b);
bool isPrime(std::int64_t n);
double average(const std::vector<double> &values);

}  // namespace mathlib
