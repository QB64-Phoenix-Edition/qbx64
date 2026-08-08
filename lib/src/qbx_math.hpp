#pragma once

#include "qbx_core.hpp"
#include "qbx_error.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <type_traits>

namespace QBC {

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr QBBool OpEq(L lhs, R rhs) noexcept {
        return ToQBBool(lhs == rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr QBBool OpNe(L lhs, R rhs) noexcept {
        return ToQBBool(lhs != rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr QBBool OpLt(L lhs, R rhs) noexcept {
        return ToQBBool(lhs < rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr QBBool OpLe(L lhs, R rhs) noexcept {
        return ToQBBool(lhs <= rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr QBBool OpGt(L lhs, R rhs) noexcept {
        return ToQBBool(lhs > rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr QBBool OpGe(L lhs, R rhs) noexcept {
        return ToQBBool(lhs >= rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr std::common_type_t<L, R> OpEqv(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return ~(static_cast<Common>(lhs) ^ static_cast<Common>(rhs));
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr std::common_type_t<L, R> OpImp(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return (~static_cast<Common>(lhs)) | static_cast<Common>(rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr std::common_type_t<L, R> OpAnd(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return static_cast<Common>(lhs) & static_cast<Common>(rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr std::common_type_t<L, R> OpOr(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return static_cast<Common>(lhs) | static_cast<Common>(rhs);
    }

    template <typename L, typename R>
    requires(std::is_arithmetic_v<L> && std::is_arithmetic_v<R>)
    static constexpr std::common_type_t<L, R> OpXor(L lhs, R rhs) noexcept {
        using Common = std::common_type_t<L, R>;
        return static_cast<Common>(lhs) ^ static_cast<Common>(rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static constexpr T OpNot(T value) noexcept {
        return ~value;
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static constexpr T OpNegate(T value) noexcept {
        return QBC::ToQBBool(!value);
    }

    template <typename L, typename R>
    requires std::is_arithmetic_v<L> && std::is_arithmetic_v<R>
    static constexpr QBBool OpAndAlso(L lhs, R rhs) noexcept {
        return QBC::ToQBBool(lhs && rhs);
    }

    template <typename L, typename R>
    requires std::is_arithmetic_v<L> && std::is_arithmetic_v<R>
    static constexpr QBBool OpOrElse(L lhs, R rhs) noexcept {
        return QBC::ToQBBool(lhs || rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static constexpr T OpAndAlso(T lhs, T rhs) noexcept {
        return QBC::ToQBBool(lhs && rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static constexpr T OpOrElse(T lhs, T rhs) noexcept {
        return QBC::ToQBBool(lhs || rhs);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline int64_t QbInt(T value) noexcept {
        return static_cast<int64_t>(std::floor(static_cast<long double>(value)));
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline double OpDiv(T lhs, T rhs) noexcept {
        if (rhs == 0) {
            Error::Raise(Error::Code::DivisionByZero);
            return 0;
        }
        const double result = static_cast<double>(lhs) / static_cast<double>(rhs);
        if (std::isnan(result)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        if (std::isinf(result)) {
            Error::Raise(Error::Code::Overflow);
            return 0;
        }
        return result;
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline int64_t OpIDiv(T lhs, T rhs) noexcept {
        const long double rhsLD = static_cast<long double>(rhs);
        const long double lhsLD = static_cast<long double>(lhs);
        if (std::isnan(rhsLD) || std::isnan(lhsLD)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        const int64_t rhsInt = static_cast<int64_t>(rhs);
        if (rhsInt == 0) {
            Error::Raise(Error::Code::DivisionByZero);
            return 0;
        }
        return static_cast<int64_t>(lhs) / rhsInt;
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline int64_t OpMod(T lhs, T rhs) noexcept {
        const long double rhsLD = static_cast<long double>(rhs);
        const long double lhsLD = static_cast<long double>(lhs);
        if (std::isnan(rhsLD) || std::isnan(lhsLD)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        const int64_t rhsInt = static_cast<int64_t>(rhs);
        if (rhsInt == 0) {
            Error::Raise(Error::Code::DivisionByZero);
            return 0;
        }
        return static_cast<int64_t>(lhs) % rhsInt;
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline T OpPow(T lhs, T rhs) noexcept {
        // Exponent of zero always yields 1 (QB defines 0^0 as 1).
        if (rhs == 0) {
            return static_cast<T>(1);
        }

        // Zero base with a negative exponent is division by zero.
        if (lhs == 0) {
            if (rhs < 0) {
                Error::Raise(Error::Code::DivisionByZero);
                return 0;
            }
            return static_cast<T>(0);
        }

        // Negative base requires an integer exponent or the result is complex.
        if (lhs < 0) {
            long double intPart = 0.0L;
            if (std::modf(static_cast<long double>(rhs), &intPart) != 0.0L) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
        }

        long double result;
        if (lhs < 0) {
            // Compute using a positive base, then apply the sign for odd integer exponents
            // and the reciprocal for negative exponents.
            const long double base = -static_cast<long double>(lhs);
            const long double exp = static_cast<long double>(rhs);
            long double intPart = 0.0L;
            std::modf(exp, &intPart);
            const long double absExp = std::fabs(exp);
            result = std::pow(base, absExp);
            if (std::fmod(intPart, 2.0L) != 0.0L) {
                result = -result;
            }
            if (exp < 0) {
                if (result == 0.0L) {
                    Error::Raise(Error::Code::DivisionByZero);
                    return 0;
                }
                result = 1.0L / result;
            }
        } else {
            result = std::pow(static_cast<long double>(lhs), static_cast<long double>(rhs));
        }

        const T typedResult = static_cast<T>(result);

        if (std::isnan(result) || std::isnan(typedResult)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        if (std::isinf(result) || std::isinf(typedResult)) {
            Error::Raise(Error::Code::Overflow);
            return 0;
        }

        return typedResult;
    }

    namespace Math {

        // Random number generator (runtime-only, cannot be constexpr)
        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Rnd(T n = static_cast<T>(1.0)) noexcept {
            (void)n;
            return static_cast<T>(std::rand()) / RAND_MAX;
        }

        // Pi constant (runtime evaluation; cannot be constexpr due to acos)
        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Pi(T multiplier = static_cast<T>(1.0)) noexcept {
            return std::acos(static_cast<T>(-1.0)) * multiplier;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T ArcSec(T value) noexcept {
            if (std::isnan(value) || std::fabs(value) < static_cast<T>(1.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::acos(static_cast<T>(1.0) / value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T ACos(T value) noexcept {
            if (std::isnan(value) || value < static_cast<T>(-1.0) || value > static_cast<T>(1.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::acos(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T ASin(T value) noexcept {
            if (std::isnan(value) || value < static_cast<T>(-1.0) || value > static_cast<T>(1.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::asin(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T ArcCot(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            // Matches QB64-PE's func_arccot: Pi/2 - Atn(value)
            const T halfPi = std::atan(static_cast<T>(1.0)) * static_cast<T>(2.0);
            return halfPi - std::atan(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T ArcCsc(T value) noexcept {
            if (std::isnan(value) || std::fabs(value) < static_cast<T>(1.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::asin(static_cast<T>(1.0) / value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Sech(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T coshValue = std::cosh(value);
            if (std::isinf(coshValue)) {
                // Argument is large enough that the true result underflows to 0.
                return static_cast<T>(0.0);
            }
            return static_cast<T>(1.0) / coshValue;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Csch(T value) noexcept {
            if (std::isnan(value) || value == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T sinhValue = std::sinh(value);
            if (sinhValue == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T result = static_cast<T>(1.0) / sinhValue;
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Coth(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T expValue = std::exp(value);
            if (std::isinf(expValue)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            const T result = (static_cast<T>(2.0) * expValue) - static_cast<T>(1.0);
            if (result == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Cos(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::cos(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Sin(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::sin(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Tan(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::tan(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Log(T value) noexcept {
            if (std::isnan(value) || value <= static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::log(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Exp(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T result = std::exp(value);
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            if (std::isnan(result)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Atn(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::atan(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T DegreesToRadians(T value) noexcept {
            return value * (Pi<T>() / static_cast<T>(180.0));
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T DegreesToGradians(T value) noexcept {
            return value * (static_cast<T>(10.0) / static_cast<T>(9.0));
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T RadiansToDegrees(T value) noexcept {
            return value * (static_cast<T>(180.0) / Pi<T>());
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T RadiansToGradians(T value) noexcept {
            return value * (Pi<T>() / static_cast<T>(200.0));
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T GradiansToDegrees(T value) noexcept {
            return value * (static_cast<T>(9.0) / static_cast<T>(10.0));
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T GradiansToRadians(T value) noexcept {
            return (value * static_cast<T>(200.0)) / Pi<T>();
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Sec(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T cosValue = std::cos(value);
            if (cosValue == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T result = static_cast<T>(1.0) / cosValue;
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Csc(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T sinValue = std::sin(value);
            if (sinValue == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T result = static_cast<T>(1.0) / sinValue;
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Cot(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T tanValue = std::tan(value);
            if (tanValue == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T result = static_cast<T>(1.0) / tanValue;
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Root(T value, T degree) noexcept {
            if (std::isnan(value) || std::isnan(degree)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            if (degree == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            if (value == static_cast<T>(0.0) && degree < static_cast<T>(0.0)) {
                Error::Raise(Error::Code::DivisionByZero);
                return 0;
            }

            // For a negative value, an odd integer degree yields a real root.
            if (value < static_cast<T>(0.0)) {
                long double intPart = 0.0L;
                if (std::modf(static_cast<long double>(degree), &intPart) != 0.0L || std::fmod(intPart, 2.0L) == 0.0L) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return 0;
                }
                const T result = -std::pow(-value, static_cast<T>(1.0) / degree);
                if (std::isnan(result) || std::isinf(result)) {
                    Error::Raise(Error::Code::Overflow);
                    return 0;
                }
                return result;
            }

            const T result = std::pow(value, static_cast<T>(1.0) / degree);
            if (std::isnan(result)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Sqrt(T value) noexcept {
            if (std::isnan(value) || value < static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::sqrt(value);
        }

        // Absolute value: templatized for all arithmetic types
        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr T Abs(T value) noexcept {
            if constexpr (std::is_floating_point_v<T>) {
                // Note: std::fabs is not constexpr, so we handle sign manually
                return value < 0 ? -value : value;
            } else if constexpr (std::is_unsigned_v<T>) {
                return value; // Already unsigned
            } else {
                return value < 0 ? -value : value;
            }
        }

        constexpr int64_t Sgn(double value) {
            return value > 0.0 ? 1 : (value < 0.0 ? -1 : 0);
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr T Int(T value) noexcept {
            if constexpr (std::is_floating_point_v<T>) {
                return static_cast<T>(std::floor(value));
            } else {
                return value;
            }
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr T Fix(T value) noexcept {
            if constexpr (std::is_floating_point_v<T>) {
                return static_cast<T>(value < 0 ? std::ceil(value) : std::floor(value));
            } else {
                return value;
            }
        }

        // Rounding functions: templatized for floating-point types
        template <typename T>
        requires std::is_floating_point_v<T>
        constexpr T Round(T value) noexcept {
            // Simple constexpr rounding: truncate to nearest integer
            T lower = std::floor(value);
            T upper = lower + static_cast<T>(1.0);
            return (value - lower) < (upper - value) ? lower : upper;
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        constexpr T Ceil(T value) noexcept {
            T floorVal = std::floor(value);
            return (floorVal == value) ? value : (floorVal + static_cast<T>(1.0));
        }

        // Type conversion functions - compile-time safe
        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr int16_t CInt(T value) noexcept {
            const double rounded = Round(static_cast<double>(value));
            if (std::isnan(rounded) || rounded > static_cast<double>(INT16_MAX) || rounded < static_cast<double>(INT16_MIN)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return static_cast<int16_t>(rounded);
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr int32_t CLng(T value) noexcept {
            const double rounded = Round(static_cast<double>(value));
            if (std::isnan(rounded) || rounded > static_cast<double>(INT32_MAX) || rounded < static_cast<double>(INT32_MIN)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return static_cast<int32_t>(rounded);
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr float CSng(T value) noexcept {
            const float result = static_cast<float>(value);
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return result;
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr double CDbl(T value) noexcept {
            return static_cast<double>(value);
        }

        // Randomize: runtime only (uses time)
        inline void Randomize(double seed, int32_t hasSeed) {
            std::srand(hasSeed ? static_cast<unsigned int>(seed) : static_cast<unsigned int>(std::time(nullptr)));
        }

        // Bitwise rotate left.  Negative shifts are treated as rotate right.
        template <typename T>
        requires std::is_integral_v<T>
        static inline T Rol(T value, int64_t shift) noexcept {
            using U = std::make_unsigned_t<T>;
            constexpr int bits = sizeof(T) * 8;
            if (bits == 0) {
                return value;
            }
            U u = static_cast<U>(value);
            shift %= bits;
            if (shift == 0) {
                return value;
            }
            if (shift < 0) {
                // Convert to equivalent right rotation.
                shift = -shift;
                u = static_cast<U>((u >> shift) | (u << (bits - shift)));
            } else {
                u = static_cast<U>((u << shift) | (u >> (bits - shift)));
            }
            return static_cast<T>(u);
        }

        // Bitwise rotate right.  Negative shifts are treated as rotate left.
        template <typename T>
        requires std::is_integral_v<T>
        static inline T Ror(T value, int64_t shift) noexcept {
            using U = std::make_unsigned_t<T>;
            constexpr int bits = sizeof(T) * 8;
            if (bits == 0) {
                return value;
            }
            U u = static_cast<U>(value);
            shift %= bits;
            if (shift == 0) {
                return value;
            }
            if (shift < 0) {
                // Convert to equivalent left rotation.
                shift = -shift;
                u = static_cast<U>((u << shift) | (u >> (bits - shift)));
            } else {
                u = static_cast<U>((u >> shift) | (u << (bits - shift)));
            }
            return static_cast<T>(u);
        }

    } // namespace Math

} // namespace QBC
