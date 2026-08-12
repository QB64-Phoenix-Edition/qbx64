#pragma once

#include <any>
#include <bit>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

namespace QBX {

    typedef struct type_mem_block {
        intptr_t offset;
        int64_t size;
        int32_t type;
        int64_t elementsize;
        int32_t image;
        int32_t sound;
    } type_mem_block;

    // Signed bit-width integer: holds exactly N bits, sign-extended on assignment.
    // Operator= accepts any arithmetic type and normalises to N bits.
    // Implicit operator int64_t() allows transparent use in all numeric expressions.
    template <uint32_t N> struct SBit {
        static_assert(N >= 1 && N <= 64, "SBit width must be 1-64");
        int64_t value{};

        SBit() noexcept = default;

        template <typename T> SBit(T v) noexcept : value(Normalize(static_cast<int64_t>(v))) {}

        template <typename T> SBit &operator=(T v) noexcept {
            value = Normalize(static_cast<int64_t>(v));
            return *this;
        }

        operator int64_t() const noexcept {
            return value;
        }

      private:
        [[nodiscard]] static int64_t Normalize(int64_t v) noexcept {
            if constexpr (N >= 64) {
                return v;
            }
            const int64_t mask = (int64_t(1) << N) - 1;
            v &= mask;
            if (v & (int64_t(1) << (N - 1))) {
                v |= ~mask;
            }
            return v;
        }
    };

    // Unsigned bit-width integer: holds exactly N bits, zero-extended on assignment.
    template <uint32_t N> struct UBit {
        static_assert(N >= 1 && N <= 64, "UBit width must be 1-64");
        uint64_t value{};

        UBit() noexcept = default;

        template <typename T> UBit(T v) noexcept : value(Normalize(static_cast<uint64_t>(v))) {}

        template <typename T> UBit &operator=(T v) noexcept {
            value = Normalize(static_cast<uint64_t>(v));
            return *this;
        }

        operator uint64_t() const noexcept {
            return value;
        }

      private:
        [[nodiscard]] static uint64_t Normalize(uint64_t v) noexcept {
            if constexpr (N >= 64) {
                return v;
            }
            return v & ((uint64_t(1) << N) - 1);
        }
    };

    // Forward declarations
    class DString;

    // Modern Data Store for DATA/READ/RESTORE
    class DataStore {
      public:
        static void Add(std::any value);
        static void Restore(intptr_t index = 0);

        template <typename T> static T Read() {
            if (m_index >= (intptr_t)m_data.size()) {
                return T{};
            }
            std::any val = m_data[m_index++];

            // Try exact match
            if (val.type() == typeid(T)) {
                return std::any_cast<T>(val);
            }

            // Helper to format a number into a DString-compatible textual form.
            auto numberToString = [](auto v) -> std::string {
                std::string s = std::to_string(v);
                if (s.find('.') != std::string::npos) {
                    while (!s.empty() && s.back() == '0') {
                        s.pop_back();
                    }
                    if (!s.empty() && s.back() == '.') {
                        s.pop_back();
                    }
                }
                return s;
            };

            // If the requested type is a string, convert any stored value to text.
            if constexpr (std::is_same_v<T, QBX::DString>) {
                if (val.type() == typeid(double)) {
                    return QBX::DString(numberToString(std::any_cast<double>(val)));
                }
                if (val.type() == typeid(int64_t)) {
                    return QBX::DString(numberToString(std::any_cast<int64_t>(val)));
                }
                if (val.type() == typeid(QBX::DString)) {
                    return std::any_cast<QBX::DString>(val);
                }
                return QBX::DString();
            }

            // Handle numeric conversions, including parsing string-form DATA items.
            if constexpr (std::is_arithmetic_v<T>) {
                if (val.type() == typeid(double))
                    return static_cast<T>(std::any_cast<double>(val));
                if (val.type() == typeid(int64_t))
                    return static_cast<T>(std::any_cast<int64_t>(val));
                if (val.type() == typeid(QBX::DString)) {
                    std::string s = std::string(std::any_cast<QBX::DString>(val));
                    if (s.empty()) {
                        return T{};
                    }
                    try {
                        if constexpr (std::is_floating_point_v<T>) {
                            size_t pos = 0;
                            long double d = 0.0L;
                            if (s.size() >= 3 && s[0] == '&') {
                                char prefix = static_cast<char>(std::toupper(static_cast<unsigned char>(s[1])));
                                int base = 10;
                                if (prefix == 'H')
                                    base = 16;
                                else if (prefix == 'O')
                                    base = 8;
                                else if (prefix == 'B')
                                    base = 2;
                                if (base != 10) {
                                    uint64_t u = std::stoull(s.substr(2), &pos, base);
                                    if (pos == 0)
                                        return T{};
                                    d = static_cast<long double>(u);
                                }
                            }
                            if (pos == 0) {
                                d = std::stold(s, &pos);
                                if (pos == 0)
                                    return T{};
                            }
                            return static_cast<T>(d);
                        } else if constexpr (std::is_integral_v<T>) {
                            size_t pos = 0;
                            if (s.size() >= 3 && s[0] == '&') {
                                char prefix = static_cast<char>(std::toupper(static_cast<unsigned char>(s[1])));
                                int base = 10;
                                if (prefix == 'H')
                                    base = 16;
                                else if (prefix == 'O')
                                    base = 8;
                                else if (prefix == 'B')
                                    base = 2;
                                if (base != 10) {
                                    uint64_t u = std::stoull(s.substr(2), &pos, base);
                                    if (pos == 0)
                                        return T{};
                                    if constexpr (std::is_signed_v<T>) {
                                        using U = std::make_unsigned_t<T>;
                                        U truncated = static_cast<U>(u);
                                        return std::bit_cast<T>(truncated);
                                    } else {
                                        return static_cast<T>(u);
                                    }
                                }
                            }
                            long long ll = std::stoll(s, &pos, 10);
                            if (pos == 0)
                                return T{};
                            return static_cast<T>(ll);
                        } else {
                            return static_cast<T>(std::stod(s));
                        }
                    } catch (...) {
                        return T{};
                    }
                }
            }

            return T{};
        }

        static size_t Size() {
            return m_data.size();
        }

      private:
        static std::vector<std::any> m_data;
        static intptr_t m_index;
    };
} // namespace QBX

#include "qbx_array.hpp"
#include "qbx_audio.hpp"
#include "qbx_clock.hpp"
#include "qbx_codec.hpp"
#include "qbx_console.hpp"
#include "qbx_core.hpp"
#include "qbx_error.hpp"
#include "qbx_filesystem.hpp"
#include "qbx_format.hpp"
#include "qbx_graphics.hpp"
#include "qbx_input_state.hpp"
#include "qbx_math.hpp"
#include "qbx_memory.hpp"
#include "qbx_shell.hpp"
#include "qbx_string.hpp"
#include "qbx_system.hpp"
