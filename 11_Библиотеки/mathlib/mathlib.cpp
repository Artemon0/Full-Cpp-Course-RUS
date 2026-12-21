#include "mathlib.h"

#include <stdexcept>

namespace mathlib {

std::int64_t add(std::int64_t a, std::int64_t b) { return a + b; }

std::int64_t multiply(std::int64_t a, std::int64_t b) { return a * b; }

std::int64_t factorial(int n) {
    if (n < 0) {
        throw std::invalid_argument("factorial: n < 0");
    }
    if (n > 20) {
        throw std::overflow_error("factorial: результат не помещается в int64_t");
    }
    std::int64_t result = 1;
    for (int i = 2; i <= n; ++i) {
        result *= i;
    }
    return result;
}

std::int64_t gcd(std::int64_t a, std::int64_t b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        const std::int64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

bool isPrime(std::int64_t n) {
    if (n < 2) return false;
    if (n % 2 == 0) return n == 2;
    for (std::int64_t d = 3; d * d <= n; d += 2) {
        if (n % d == 0) return false;
    }
    return true;
}

double average(const std::vector<double> &values) {
    if (values.empty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (double value : values) {
        sum += value;
    }
    return sum / static_cast<double>(values.size());
}

}  // namespace mathlib
