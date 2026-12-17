#pragma once

#include "qbx_boolean.hpp"
#include "diagnostics/qbx_error.hpp"
#include "string/qbx_string_util.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <numbers>
#include <type_traits>

namespace QBX {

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
        return QBX::ToQBBool(!value);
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

        // Pi constant (now constexpr via std::numbers::pi_v<T>)
        template <typename T>
        requires std::is_floating_point_v<T>
        inline constexpr T Pi(T multiplier = static_cast<T>(1.0)) noexcept {
            return std::numbers::pi_v<T> * multiplier;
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
        inline T ACosh(T value) noexcept {
            if (std::isnan(value) || value < static_cast<T>(1.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::acosh(value);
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
        inline T ASinh(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::asinh(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T ATanh(T value) noexcept {
            if (std::isnan(value) || value <= static_cast<T>(-1.0) || value >= static_cast<T>(1.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::atanh(value);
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
            const T tanhValue = std::tanh(value);
            if (tanhValue == static_cast<T>(0.0)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            const T result = static_cast<T>(1.0) / tanhValue;
            if (std::isinf(result)) {
                Error::Raise(Error::Code::Overflow);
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
        inline T Sinh(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::sinh(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Tanh(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::tanh(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Cosh(T value) noexcept {
            if (std::isnan(value)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::cosh(value);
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
        inline T Atan2(T y, T x) noexcept {
            if (std::isnan(y) || std::isnan(x)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::atan2(y, x);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Hypot(T x, T y) noexcept {
            if (std::isnan(x) || std::isnan(y)) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
            return std::hypot(x, y);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline constexpr T DegreesToRadians(T value) noexcept {
            return value * (Pi<T>() / static_cast<T>(180.0));
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline constexpr T DegreesToGradians(T value) noexcept {
            return value * (static_cast<T>(10.0) / static_cast<T>(9.0));
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline constexpr T RadiansToDegrees(T value) noexcept {
            return value * (static_cast<T>(180.0) / Pi<T>());
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline constexpr T RadiansToGradians(T value) noexcept {
            return value * (static_cast<T>(200.0) / Pi<T>());
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline constexpr T GradiansToDegrees(T value) noexcept {
            return value * (static_cast<T>(9.0) / static_cast<T>(10.0));
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline constexpr T GradiansToRadians(T value) noexcept {
            return (value * Pi<T>()) / static_cast<T>(200.0);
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

        template <typename T>
        requires std::is_arithmetic_v<T>
        constexpr int64_t Sgn(T value) noexcept {
            return value > static_cast<T>(0) ? 1 : (value < static_cast<T>(0) ? -1 : 0);
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        inline T Int(T value) noexcept {
            if constexpr (std::is_floating_point_v<T>) {
                return static_cast<T>(std::floor(value));
            } else {
                return value;
            }
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        inline T Fix(T value) noexcept {
            if constexpr (std::is_floating_point_v<T>) {
                return static_cast<T>(value < 0 ? std::ceil(value) : std::floor(value));
            } else {
                return value;
            }
        }

        // Rounding functions: templatized for floating-point types
        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Round(T value) noexcept {
            // QB64-PE uses round-to-nearest, ties-to-even (banker's rounding).
            return std::nearbyint(value);
        }

        template <typename T>
        requires std::is_floating_point_v<T>
        inline T Ceil(T value) noexcept {
            T floorVal = std::floor(value);
            return (floorVal == value) ? value : (floorVal + static_cast<T>(1.0));
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        inline T Clamp(T value, T lo, T hi) noexcept {
            if (value < lo) {
                return lo;
            }
            if (value > hi) {
                return hi;
            }
            return value;
        }

        // Type conversion functions
        template <typename T>
        requires std::is_arithmetic_v<T>
        inline int16_t CInt(T value) noexcept {
            const long double rounded = Round(static_cast<long double>(value));
            if (std::isnan(rounded) || rounded > static_cast<long double>(INT16_MAX) || rounded < static_cast<long double>(INT16_MIN)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return static_cast<int16_t>(rounded);
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        inline int32_t CLng(T value) noexcept {
            const long double rounded = Round(static_cast<long double>(value));
            if (std::isnan(rounded) || rounded > static_cast<long double>(INT32_MAX) || rounded < static_cast<long double>(INT32_MIN)) {
                Error::Raise(Error::Code::Overflow);
                return 0;
            }
            return static_cast<int32_t>(rounded);
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        inline float CSng(T value) noexcept {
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

        template <typename Target, typename Source> inline constexpr Target Cast(Source value) noexcept {
            if constexpr (std::is_floating_point_v<Source> && std::is_integral_v<Target>) {
                if (value < 0) {
                    return static_cast<Target>(static_cast<int64_t>(value));
                } else {
                    return static_cast<Target>(static_cast<uint64_t>(value));
                }
            }
            return static_cast<Target>(value);
        }

        // Bitwise rotate left.  Negative shifts are treated as rotate right.
        template <typename T>
        requires std::is_integral_v<T>
        inline constexpr T Shl(T value, int64_t shift) noexcept {
            using U = std::make_unsigned_t<T>;
            constexpr int bits = sizeof(T) * 8;
            shift &= (bits - 1);
            return static_cast<T>(static_cast<U>(value) << shift);
        }

        template <typename T>
        requires std::is_integral_v<T>
        inline constexpr T Shr(T value, int64_t shift) noexcept {
            using U = std::make_unsigned_t<T>;
            constexpr int bits = sizeof(T) * 8;
            shift &= (bits - 1);
            return static_cast<T>(static_cast<U>(value) >> shift);
        }

        template <typename T>
        requires std::is_integral_v<T>
        inline constexpr T Rol(T value, int64_t shift) noexcept {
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
        inline constexpr T Ror(T value, int64_t shift) noexcept {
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

        // Convert an arbitrarily-sized signed/unsigned integer value to a fixed-width
        // integer type using two's-complement wrap-around (QB-style overflow).
        template <typename T>
        requires std::is_integral_v<T>
        inline T ToInteger(__int128 value) noexcept {
            constexpr int bits = static_cast<int>(sizeof(T)) * 8;
            const unsigned __int128 mask = (bits == 128) ? ~static_cast<unsigned __int128>(0) : ((static_cast<unsigned __int128>(1) << bits) - 1);
            const unsigned __int128 u = static_cast<unsigned __int128>(value) & mask;
            T result;
            std::memcpy(&result, &u, sizeof(T));
            return result;
        }

        template <typename T>
        requires std::is_arithmetic_v<T>
        inline T Val(const char *s) {
            if (!s) {
                return T(0);
            }

            const char *p = s;
            while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
                ++p;
            }

            bool neg = false;
            if (*p == '+' || *p == '-') {
                neg = (*p == '-');
                ++p;
            }

            if (*p == '&') {
                const char baseChar = QBX::String::ToUpper(*(p + 1));
                int base = 0;
                if (baseChar == 'H') {
                    base = 16;
                } else if (baseChar == 'O') {
                    base = 8;
                } else if (baseChar == 'B') {
                    base = 2;
                } else {
                    return T(0);
                }
                p += 2;

                unsigned __int128 mag = 0;
                bool any = false;
                while (*p) {
                    int digit = -1;
                    const char c = QBX::String::ToUpper(*p);
                    if (c >= '0' && c <= '9') {
                        digit = c - '0';
                    } else if (base == 16 && c >= 'A' && c <= 'F') {
                        digit = 10 + (c - 'A');
                    }
                    if (digit < 0 || digit >= base) {
                        break;
                    }
                    mag = mag * base + static_cast<unsigned __int128>(digit);
                    any = true;
                    ++p;
                }
                if (!any) {
                    return T(0);
                }
                const __int128 signedValue = neg ? -static_cast<__int128>(mag) : static_cast<__int128>(mag);
                if constexpr (std::is_floating_point_v<T>) {
                    return static_cast<T>(static_cast<long double>(signedValue));
                } else {
                    return ToInteger<T>(signedValue);
                }
            }

            // Build a normalized decimal/exponential prefix for strtold and then
            // parse the integer portion manually if an integer target is requested.
            std::string num;
            if (neg) {
                num += '-';
            }
            bool hasDigits = false;
            while (*p >= '0' && *p <= '9') {
                num += *p;
                hasDigits = true;
                ++p;
            }
            [[maybe_unused]] bool hasDot = false;
            if (*p == '.') {
                hasDot = true;
                num += '.';
                ++p;
                while (*p >= '0' && *p <= '9') {
                    num += *p;
                    hasDigits = true;
                    ++p;
                }
            }
            if (hasDigits && (*p == 'e' || *p == 'E' || *p == 'd' || *p == 'D' || *p == 'f' || *p == 'F')) {
                num += 'e';
                ++p;
                if (*p == '+' || *p == '-') {
                    num += *p;
                    ++p;
                }
                bool expDigits = false;
                while (*p >= '0' && *p <= '9') {
                    num += *p;
                    expDigits = true;
                    ++p;
                }
                if (!expDigits) {
                    // Roll back the dangling exponent marker/sign so it is not part of the number.
                    while (!num.empty() && (num.back() == 'e' || num.back() == '+' || num.back() == '-')) {
                        num.pop_back();
                    }
                }
            }
            if (!hasDigits) {
                return T(0);
            }

            if constexpr (std::is_floating_point_v<T>) {
                char *end = nullptr;
                const long double v = std::strtold(num.c_str(), &end);
                (void)end;
                if (std::isnan(v) || std::isinf(v)) {
                    return T(0);
                }
                return static_cast<T>(v);
            } else {
                __int128 mag = 0;
                const char *q = num.c_str();
                if (*q == '-') {
                    ++q;
                }
                while (*q >= '0' && *q <= '9') {
                    mag = mag * 10 + static_cast<__int128>(*q - '0');
                    ++q;
                }
                if (*q == 'e' || *q == 'E') {
                    ++q;
                    bool expNeg = false;
                    if (*q == '+' || *q == '-') {
                        expNeg = (*q == '-');
                        ++q;
                    }
                    int64_t exp = 0;
                    while (*q >= '0' && *q <= '9') {
                        exp = exp * 10 + (*q - '0');
                        ++q;
                    }
                    if (expNeg) {
                        while (exp-- > 0 && mag != 0) {
                            mag /= 10;
                        }
                    } else {
                        while (exp-- > 0) {
                            mag *= 10;
                        }
                    }
                }
                return ToInteger<T>(neg ? -mag : mag);
            }
        }

        template <typename T, typename U>
        requires(std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
        inline auto Min(T a, U b) noexcept {
            using C = std::common_type_t<T, U>;
            return std::min(static_cast<C>(a), static_cast<C>(b));
        }

        template <typename T, typename U>
        requires(std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
        inline auto Max(T a, U b) noexcept {
            using C = std::common_type_t<T, U>;
            return std::max(static_cast<C>(a), static_cast<C>(b));
        }

        template <typename V, typename L, typename H>
        requires(std::is_arithmetic_v<V> && std::is_arithmetic_v<L> && std::is_arithmetic_v<H>)
        inline auto Clamp(V value, L low, H high) noexcept {
            using C = std::common_type_t<V, L, H>;
            C v = static_cast<C>(value);
            C lo = static_cast<C>(low);
            C hi = static_cast<C>(high);
            if (lo > hi) {
                std::swap(lo, hi);
            }
            if (v < lo) {
                return lo;
            }
            if (v > hi) {
                return hi;
            }
            return v;
        }

    } // namespace Math

} // namespace QBX
