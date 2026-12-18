#pragma once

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
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

#include "input/qbx_input_state.hpp"
#include "diagnostics/qbx_log.hpp"
#include "events/qbx_signal.hpp"
#include "string/qbx_string.hpp"
#include "events/qbx_timer.hpp"
#include "events/qbx_uevent.hpp"

namespace QBX {

    enum class MemBlockState : uint32_t {
        Uninitialized = 0,
        Active = 1,
        Freed = 2,
    };

    typedef struct type_mem_block {
        intptr_t offset;
        int64_t size;
        int32_t type;
        int64_t elementsize;
        int64_t image;
        int64_t sound;
        uint64_t lifetime; // MemBlockState sentinel or a runtime lifetime ID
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

    // DATA/READ/RESTORE backing store.
    // All DATA items are emitted by the compiler as a single contiguous byte buffer
    // plus an offset table. READ parses the current item on demand, and RESTORE
    // resets the item index. This matches QB64-PE's flat data buffer and avoids
    // the per-item std::any/DString overhead that made large DATA sets slow.
    class DataStore {
      public:
        static void SetData(const char *data, const size_t *offsets, size_t count);
        static void Restore(intptr_t index = 0);

        template <typename T> static T Read() {
            if (m_index >= m_count) {
                RaiseOutOfData();
                return T{};
            }
            std::string_view item(m_data + m_offsets[m_index], m_offsets[m_index + 1] - m_offsets[m_index]);
            ++m_index;

            if constexpr (std::is_same_v<T, QBX::DString>) {
                // Quoted DATA items have their surrounding double quotes removed.
                // Spaces inside the quotes are preserved, exactly as QB64-PE does.
                if (item.size() >= 2 && item.front() == '"' && item.back() == '"') {
                    return QBX::DString(item.data() + 1, static_cast<int64_t>(item.size() - 2));
                }
                // Unquoted items are trimmed of surrounding whitespace.
                std::string_view trimmed = TrimItem(item);
                return QBX::DString(trimmed.data(), static_cast<int64_t>(trimmed.size()));
            }

            if constexpr (std::is_arithmetic_v<T>) {
                if (item.empty()) {
                    return T{};
                }
                std::string s(TrimItem(item));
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

            return T{};
        }

        static size_t Size() {
            return m_count;
        }

      private:
        static void RaiseOutOfData();

        [[nodiscard]] static bool IsDataSpace(char c) noexcept {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
        }

        [[nodiscard]] static std::string_view TrimItem(std::string_view s) noexcept {
            std::size_t start = 0;
            while (start < s.size() && IsDataSpace(s[start])) {
                ++start;
            }
            std::size_t end = s.size();
            while (end > start && IsDataSpace(s[end - 1])) {
                --end;
            }
            return s.substr(start, end - start);
        }

        static const char *m_data;
        static const size_t *m_offsets;
        static size_t m_count;
        static size_t m_index;
    };
} // namespace QBX

#include "audio/qbx_audio.hpp"
#include "array/qbx_array.hpp"
#include "math/qbx_boolean.hpp"
#include "clock/qbx_clock.hpp"
#include "codec/qbx_codec.hpp"
#include "console/qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "filesystem/qbx_fileio.hpp"
#include "filesystem/qbx_filesystem.hpp"
#include "console/qbx_format.hpp"
#include "graphics/qbx_gl.hpp"
#include "graphics/qbx_graphics.hpp"
#include "gui/qbx_gui.hpp"
#include "input/qbx_input_state.hpp"
#include "filesystem/qbx_io.hpp"
#include "math/qbx_math.hpp"
#include "string/qbx_mbf.hpp"
#include "memory/qbx_memory.hpp"
#include "network/qbx_network.hpp"
#include "math/qbx_random.hpp"
#include "system/qbx_shell.hpp"
#include "system/qbx_system.hpp"
#include "window/qbx_window.hpp"
