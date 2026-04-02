#pragma once

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>

namespace QBC {

    template <typename T> static inline constexpr int32_t bool_to_basic(T value) {
        return value ? -1 : 0;
    }

    template <typename T> static inline constexpr bool basic_is_true(T value) {
        return value != 0;
    }

    static inline constexpr int64_t op_not(int64_t value) {
        return ~value;
    }

    static inline constexpr int64_t op_and(int64_t lhs, int64_t rhs) {
        return lhs & rhs;
    }

    static inline constexpr int64_t op_or(int64_t lhs, int64_t rhs) {
        return lhs | rhs;
    }

    static inline constexpr int64_t op_xor(int64_t lhs, int64_t rhs) {
        return lhs ^ rhs;
    }

    static inline constexpr int64_t op_eqv(int64_t lhs, int64_t rhs) {
        return ~(lhs ^ rhs);
    }

    static inline constexpr int64_t op_imp(int64_t lhs, int64_t rhs) {
        return (~lhs) | rhs;
    }

    static inline constexpr int32_t op_andalso(int64_t lhs, int64_t rhs) {
        return bool_to_basic(basic_is_true(lhs) && basic_is_true(rhs));
    }

    static inline constexpr int32_t op_orelse(int64_t lhs, int64_t rhs) {
        return bool_to_basic(basic_is_true(lhs) || basic_is_true(rhs));
    }

    static inline constexpr int32_t func__negate(int64_t value) {
        return bool_to_basic(!basic_is_true(value));
    }

    inline double func_rnd(float n = 1.0f) {
        (void)n;
        return static_cast<double>(std::rand()) / RAND_MAX;
    }

    inline double func_pi(double multiplier = 1.0) {
        return std::acos(-1.0) * multiplier;
    }

    inline double func_acos(double value) {
        return std::acos(value);
    }

    inline double func_asin(double value) {
        return std::asin(value);
    }

    inline double func_arcsec(double value) {
        return std::acos(1.0 / value);
    }

    inline double func_arccot(double value) {
        return std::atan(1.0 / value);
    }

    inline double func_arccsc(double value) {
        return std::asin(1.0 / value);
    }

    inline double func_sech(double value) {
        return 1.0 / std::cosh(value);
    }

    inline double func_csch(double value) {
        return 1.0 / std::sinh(value);
    }

    inline double func_coth(double value) {
        return 2.0 * std::exp(value) - 1.0;
    }

    inline double func_cos(double value) {
        return std::cos(value);
    }

    inline double func_sin(double value) {
        return std::sin(value);
    }

    inline double func_tan(double value) {
        return std::tan(value);
    }

    inline double func_log(double value) {
        return std::log(value);
    }

    inline double func_exp(double value) {
        return std::exp(value);
    }

    inline double func_atn(double value) {
        return std::atan(value);
    }

    inline double func_d2r(double value) {
        return value * (func_pi() / 180.0);
    }

    inline double func_d2g(double value) {
        return value * (10.0 / 9.0);
    }

    inline double func_r2d(double value) {
        return value * (180.0 / func_pi());
    }

    inline double func_r2g(double value) {
        return value * (func_pi() / 200.0);
    }

    inline double func_g2d(double value) {
        return value * (9.0 / 10.0);
    }

    inline double func_g2r(double value) {
        return (value * 200.0) / func_pi();
    }

    inline double func_sec(double value) {
        return 1.0 / std::cos(value);
    }

    inline double func_csc(double value) {
        return 1.0 / std::sin(value);
    }

    inline double func_cot(double value) {
        return 1.0 / std::tan(value);
    }

    inline double func_sqr(double value) {
        return std::sqrt(value);
    }

    inline double func_root(double value, double degree) {
        return std::pow(value, 1.0 / degree);
    }

    inline double func_abs(double value) {
        return std::fabs(value);
    }

    static inline constexpr int64_t func_sgn(double value) {
        return value > 0.0 ? 1 : (value < 0.0 ? -1 : 0);
    }

    inline double func_int(double value) {
        return std::floor(value);
    }

    inline double func_fix(double value) {
        return std::trunc(value);
    }

    inline double func_round(double value) {
        return std::round(value);
    }

    inline double func_ceil(double value) {
        return std::ceil(value);
    }

    inline uint32_t func_rgb32(int32_t r, int32_t g, int32_t b, int32_t a = 255) {
        return (static_cast<uint32_t>(a & 0xFF) << 24) | (static_cast<uint32_t>(r & 0xFF) << 16) | (static_cast<uint32_t>(g & 0xFF) << 8) |
               static_cast<uint32_t>(b & 0xFF);
    }

    inline std::string func_chr(int32_t code) {
        char c = static_cast<char>(code);
        return std::string(1, c);
    }

    inline int32_t func_asc(const std::string &s, intptr_t pos = 1) {
        if (pos < 1 || pos > static_cast<intptr_t>(s.size())) {
            return 0;
        }
        return static_cast<uint8_t>(s[static_cast<size_t>(pos - 1)]);
    }

    inline double func_timer(double accuracy = 0.001) {
        using Clock = std::chrono::system_clock;
        const auto now = Clock::now();
        const auto epochSeconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
        const auto daySeconds = epochSeconds.count() % 86400;
        const auto fractional =
            std::chrono::duration<double>(now.time_since_epoch()).count() - std::floor(std::chrono::duration<double>(now.time_since_epoch()).count());
        double result = static_cast<double>(daySeconds) + fractional;
        if (accuracy > 0.0) {
            result = std::round(result / accuracy) * accuracy;
        }
        return result;
    }

    inline void sub_randomize(double seed, int32_t hasSeed) {
        std::srand(hasSeed ? static_cast<unsigned int>(seed) : static_cast<unsigned int>(std::time(nullptr)));
    }

} // namespace QBC
