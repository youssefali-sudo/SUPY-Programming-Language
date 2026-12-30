#pragma once
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <algorithm>

namespace supy::stdlib::math {

inline std::int64_t checked_add(std::int64_t a, std::int64_t b) {
    if ((b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) ||
        (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b))
        throw std::overflow_error("integer addition overflow");
    return a + b;
}

inline std::int64_t checked_sub(std::int64_t a, std::int64_t b) {
    if ((b < 0 && a > std::numeric_limits<std::int64_t>::max() + b) ||
        (b > 0 && a < std::numeric_limits<std::int64_t>::min() + b))
        throw std::overflow_error("integer subtraction overflow");
    return a - b;
}

inline std::int64_t checked_mul(std::int64_t a, std::int64_t b) {
    constexpr auto min = std::numeric_limits<std::int64_t>::min();
    constexpr auto max = std::numeric_limits<std::int64_t>::max();
    if (a > 0) {
        if ((b > 0 && a > max / b) || (b < 0 && b < min / a))
            throw std::overflow_error("integer multiplication overflow");
    } else if (a < 0) {
        if ((b > 0 && a < min / b) || (b < 0 && b < max / a))
            throw std::overflow_error("integer multiplication overflow");
    }
    return a * b;
}

inline std::int64_t checked_div(std::int64_t a, std::int64_t b) {
    if (b == 0) throw std::domain_error("integer division by zero");
    if (a == std::numeric_limits<std::int64_t>::min() && b == -1)
        throw std::overflow_error("integer division overflow");
    return a / b;
}

inline std::int64_t checked_mod(std::int64_t a, std::int64_t b) {
    if (b == 0) throw std::domain_error("integer modulo by zero");
    // C++ would overflow for INT64_MIN % -1 even though the mathematical result is zero.
    if (a == std::numeric_limits<std::int64_t>::min() && b == -1) return 0;
    return a % b;
}

inline std::int64_t checked_abs(std::int64_t value) {
    if (value == std::numeric_limits<std::int64_t>::min())
        throw std::overflow_error("integer absolute-value overflow");
    return value < 0 ? -value : value;
}

inline std::int64_t checked_pow(std::int64_t base, std::uint32_t exponent) {
    std::int64_t result = 1;
    while (exponent != 0) {
        if ((exponent & 1U) != 0) result = checked_mul(result, base);
        exponent >>= 1U;
        if (exponent != 0) base = checked_mul(base, base);
    }
    return result;
}

template<class T>
constexpr T clamp(T value, T lower, T upper) {
    if (upper < lower) throw std::invalid_argument("invalid clamp range");
    return std::min(upper, std::max(lower, value));
}

inline std::uint64_t gcd(std::uint64_t a, std::uint64_t b) {
    while (b != 0) { const auto remainder = a % b; a = b; b = remainder; }
    return a;
}

} // namespace supy::stdlib::math
