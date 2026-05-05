#pragma once

#include <concepts>
#include <cstdint>

namespace QBC {

    using QBBool = int32_t;

    static constexpr QBBool QBFalse = 0;
    static constexpr QBBool QBTrue = -1;

    template <typename T>
    requires std::convertible_to<T, bool>
    [[nodiscard]] static constexpr QBBool ToQBBool(T expression) noexcept {
        return -(bool(expression));
    }

} // namespace QBC
