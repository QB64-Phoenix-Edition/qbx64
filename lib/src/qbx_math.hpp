#pragma once

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <string>
#include <type_traits>

// TODO: Implement error handling!

namespace QBC {
    using QBBool = int32_t;

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr QBBool ToQBBool(T value) noexcept {
        return -bool(value);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr QBBool OpEq(L lhs, R rhs) noexcept {
        return ToQBBool(lhs == rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr QBBool OpNe(L lhs, R rhs) noexcept {
        return ToQBBool(lhs != rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr QBBool OpLt(L lhs, R rhs) noexcept {
        return ToQBBool(lhs < rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr QBBool OpLe(L lhs, R rhs) noexcept {
        return ToQBBool(lhs <= rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr QBBool OpGt(L lhs, R rhs) noexcept {
        return ToQBBool(lhs > rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr QBBool OpGe(L lhs, R rhs) noexcept {
        return ToQBBool(lhs >= rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr std::common_type_t<L, R> OpEqv(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return ~(static_cast<Common>(lhs) ^ static_cast<Common>(rhs));
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr std::common_type_t<L, R> OpImp(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return (~static_cast<Common>(lhs)) | static_cast<Common>(rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr std::common_type_t<L, R> OpAnd(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return static_cast<Common>(lhs) & static_cast<Common>(rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr std::common_type_t<L, R> OpOr(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return static_cast<Common>(lhs) | static_cast<Common>(rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static inline constexpr std::common_type_t<L, R> OpXor(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return static_cast<Common>(lhs) ^ static_cast<Common>(rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr T OpNot(T value) noexcept {
        return ~value;
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr T OpNegate(T value) noexcept {
        return QBC::ToQBBool(!value);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr T OpAndAlso(T lhs, T rhs) noexcept {
        return QBC::ToQBBool(lhs && rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr T OpOrElse(T lhs, T rhs) noexcept {
        return QBC::ToQBBool(lhs || rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline int64_t QbInt(T value) noexcept {
        return static_cast<int64_t>(std::floor(static_cast<long double>(value)));
    }

    static inline int64_t QbInt(bool value) noexcept {
        return value ? static_cast<int64_t>(-1) : static_cast<int64_t>(0);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr int64_t OpIDiv(T lhs, T rhs) noexcept {
        return static_cast<int64_t>(lhs) / static_cast<int64_t>(rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr int64_t OpMod(T lhs, T rhs) noexcept {
        return static_cast<int64_t>(lhs) % static_cast<int64_t>(rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline T OpPow(T lhs, T rhs) noexcept {
        return static_cast<T>(std::pow(static_cast<long double>(lhs), static_cast<long double>(rhs)));
    }

    // Random number generator (runtime-only, cannot be constexpr)
    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_rnd(T n = static_cast<T>(1.0)) noexcept {
        (void)n;
        return static_cast<T>(std::rand()) / RAND_MAX;
    }

    // Pi constant (runtime evaluation; cannot be constexpr due to acos)
    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_pi(T multiplier = static_cast<T>(1.0)) noexcept {
        return std::acos(static_cast<T>(-1.0)) * multiplier;
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_arcsec(T value) noexcept {
        return std::acos(static_cast<T>(1.0) / value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_acos(T value) noexcept {
        return std::acos(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_asin(T value) noexcept {
        return std::asin(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_arccot(T value) noexcept {
        return std::atan(static_cast<T>(1.0) / value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_arccsc(T value) noexcept {
        return std::asin(static_cast<T>(1.0) / value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_sech(T value) noexcept {
        return static_cast<T>(1.0) / std::cosh(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_csch(T value) noexcept {
        return static_cast<T>(1.0) / std::sinh(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_coth(T value) noexcept {
        return static_cast<T>(2.0) * std::exp(value) - static_cast<T>(1.0);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_cos(T value) noexcept {
        return std::cos(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_sin(T value) noexcept {
        return std::sin(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_tan(T value) noexcept {
        return std::tan(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_log(T value) noexcept {
        return std::log(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_exp(T value) noexcept {
        return std::exp(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_atn(T value) noexcept {
        return std::atan(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_d2r(T value) noexcept {
        return value * (func_pi<T>() / static_cast<T>(180.0));
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_d2g(T value) noexcept {
        return value * (static_cast<T>(10.0) / static_cast<T>(9.0));
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_r2d(T value) noexcept {
        return value * (static_cast<T>(180.0) / func_pi<T>());
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_r2g(T value) noexcept {
        return value * (func_pi<T>() / static_cast<T>(200.0));
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_g2d(T value) noexcept {
        return value * (static_cast<T>(9.0) / static_cast<T>(10.0));
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_g2r(T value) noexcept {
        return (value * static_cast<T>(200.0)) / func_pi<T>();
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_sec(T value) noexcept {
        return static_cast<T>(1.0) / std::cos(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_csc(T value) noexcept {
        return static_cast<T>(1.0) / std::sin(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_cot(T value) noexcept {
        return static_cast<T>(1.0) / std::tan(value);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_root(T value, T degree) noexcept {
        return std::pow(value, static_cast<T>(1.0) / degree);
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    inline T func_sqr(T value) noexcept {
        return std::sqrt(value);
    }

    // Absolute value: templatized for all arithmetic types
    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr T func_abs(T value) noexcept {
        if constexpr (std::is_floating_point_v<T>) {
            // Note: std::fabs is not constexpr, so we handle sign manually
            return value < 0 ? -value : value;
        } else if constexpr (std::is_unsigned_v<T>) {
            return value; // Already unsigned
        } else {
            return value < 0 ? -value : value;
        }
    }

    static inline constexpr int64_t func_sgn(double value) {
        return value > 0.0 ? 1 : (value < 0.0 ? -1 : 0);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr T func_int(T value) noexcept {
        if constexpr (std::is_floating_point_v<T>) {
            return static_cast<T>(std::floor(value));
        } else {
            return value;
        }
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr T func_fix(T value) noexcept {
        if constexpr (std::is_floating_point_v<T>) {
            return static_cast<T>(value < 0 ? std::ceil(value) : std::floor(value));
        } else {
            return value;
        }
    }

    // Rounding functions: templatized for floating-point types
    template <typename T>
    requires std::is_floating_point_v<T>
    static inline constexpr T func_round(T value) noexcept {
        // Simple constexpr rounding: truncate to nearest integer
        T lower = std::floor(value);
        T upper = lower + static_cast<T>(1.0);
        return (value - lower) < (upper - value) ? lower : upper;
    }

    template <typename T>
    requires std::is_floating_point_v<T>
    static inline constexpr T func_ceil(T value) noexcept {
        T floor_val = std::floor(value);
        return (floor_val == value) ? value : (floor_val + static_cast<T>(1.0));
    }

    // Type conversion functions - compile-time safe
    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr int16_t func_cint(T value) noexcept {
        return static_cast<int16_t>(value);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr int32_t func_clng(T value) noexcept {
        return static_cast<int32_t>(value);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr float func_csng(T value) noexcept {
        return static_cast<float>(value);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr double func_cdbl(T value) noexcept {
        return static_cast<double>(value);
    }

    // RGBA color packing: compile-time constant safe
    static inline constexpr uint32_t func_rgb32(int32_t r, int32_t g, int32_t b, int32_t a = 255) noexcept {
        return (static_cast<uint32_t>(a & 0xFF) << 24) | (static_cast<uint32_t>(r & 0xFF) << 16) | (static_cast<uint32_t>(g & 0xFF) << 8) |
               static_cast<uint32_t>(b & 0xFF);
    }

    static inline constexpr int32_t func_red32(uint32_t color) noexcept {
        return static_cast<int32_t>((color >> 16) & 0xFF);
    }

    static inline constexpr int32_t func_green32(uint32_t color) noexcept {
        return static_cast<int32_t>((color >> 8) & 0xFF);
    }

    static inline constexpr int32_t func_blue32(uint32_t color) noexcept {
        return static_cast<int32_t>(color & 0xFF);
    }

    static inline constexpr int32_t func_alpha32(uint32_t color) noexcept {
        return static_cast<int32_t>((color >> 24) & 0xFF);
    }

    static inline constexpr int32_t func_rgb(int32_t, int32_t, int32_t, int32_t) noexcept {
        return 0;
    }

    static inline constexpr int32_t func_rgba(int32_t, int32_t, int32_t, int32_t, int32_t) noexcept {
        return 0;
    }

    static inline constexpr int32_t func_red(int32_t, int32_t) noexcept {
        return 0;
    }

    static inline constexpr int32_t func_green(int32_t, int32_t) noexcept {
        return 0;
    }

    static inline constexpr int32_t func_blue(int32_t, int32_t) noexcept {
        return 0;
    }

    static inline constexpr int32_t func_alpha(int32_t, int32_t) noexcept {
        return 255;
    }

    // Character from code point: string construction requires runtime
    inline std::string func_chr(int32_t code) noexcept {
        char c = static_cast<char>(code);
        return std::string(1, c);
    }

    // ASCII code from string: runtime operation
    inline int32_t func_asc(const std::string &s, intptr_t pos = 1) noexcept {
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
