// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_string.hpp"

#include "diagnostics/qbx_error.hpp"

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
        long double rounded = std::nearbyintl(value);

        // QB64-PE's func__bin_float guards against values near 2^63 so the
        // rounded integer can still be expressed as a 64-bit two's-complement
        // pattern (allowing values above INT64_MAX to expand to 64 bits).
        constexpr long double MaxRounded = 9223372036854776000.0L; // 2^63 + 192

        if (rounded > MaxRounded || rounded < static_cast<long double>(INT64_MIN)) {
            Error::Raise(Error::Code::Overflow);
            return DString("0");
        }

        // Values above INT64_MAX are converted through uint64_t so the top
        // bit is preserved, then reinterpreted for BinFromInt64.
        uint64_t uivalue;
        if (rounded >= 0.0L) {
            uivalue = static_cast<uint64_t>(rounded);
        } else {
            uivalue = static_cast<uint64_t>(static_cast<int64_t>(rounded));
        }

        return BinFromInt64(static_cast<int64_t>(uivalue), FloatBits);
    }

} // namespace QBX
