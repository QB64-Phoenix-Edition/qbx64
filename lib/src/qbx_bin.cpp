#include "qbx_string.hpp"

#include "qbx_error.hpp"

#include <cmath>
#include <cstdint>
#include <string>

namespace QBX {

    namespace {

        constexpr int32_t FloatBits = 32;

        DString BinFromInt64(int64_t value, int32_t bits) {
            if (value == 0) {
                return DString("0");
            }

            const auto u = static_cast<uint64_t>(value);
            const bool neg = value < 0;
            int32_t msb = 0;

            if (neg) {
                auto v = u;
                for (int32_t i = 1; i <= 64; ++i) {
                    if ((v & 1ULL) == 0) {
                        msb = i;
                    }
                    v >>= 1;
                }

                if (msb >= bits) {
                    // Expand to the next 16/32/64-bit boundary.
                    int32_t expanded = 64;
                    if (msb < 32) {
                        expanded = 32;
                    }
                    if (msb < 16) {
                        expanded = 16;
                    }
                    msb = expanded;
                } else {
                    msb = bits;
                }
            } else {
                auto v = u;
                for (int32_t i = 1; i <= 64; ++i) {
                    if ((v & 1ULL) != 0) {
                        msb = i;
                    }
                    v >>= 1;
                }
            }

            if (msb <= 0) {
                return DString("0");
            }

            std::string result;
            result.reserve(static_cast<std::size_t>(msb));
            for (int32_t i = msb - 1; i >= 0; --i) {
                result.push_back((u & (1ULL << i)) ? '1' : '0');
            }
            return DString(result);
        }

    } // namespace

    DString DString::Bin(int64_t value, int32_t bits) {
        return BinFromInt64(value, bits);
    }

    DString DString::Bin(long double value) {
        if (value > static_cast<long double>(INT64_MAX) || value < static_cast<long double>(INT64_MIN)) {
            Error::Raise(Error::Code::Overflow);
            return DString("0");
        }

        const auto ivalue = static_cast<int64_t>(value); // integer part (truncates toward zero)
        return BinFromInt64(ivalue, FloatBits);
    }

} // namespace QBX
