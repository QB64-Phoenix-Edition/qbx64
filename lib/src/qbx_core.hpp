#pragma once

#include <cstdint>
#include <type_traits>

namespace QBC {
    using QBBool = int32_t;

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr QBBool ToQBBool(T value) noexcept {
        return -bool(value);
    }

    template <typename T>
    requires std::is_arithmetic_v<T>
    static inline constexpr bool FromQBBool(T value) noexcept {
        return value != 0;
    }
} // namespace QBC