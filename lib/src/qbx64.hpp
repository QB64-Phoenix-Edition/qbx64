#pragma once

#include <any>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace QBC {

    typedef struct type_mem_block {
        intptr_t offset;
        int64_t size;
        int32_t type;
        int64_t elementsize;
    } type_mem_block;

    // Signed bit-width integer: holds exactly N bits, sign-extended on assignment.
    // Operator= accepts any arithmetic type and normalises to N bits.
    // Implicit operator int64_t() allows transparent use in all numeric expressions.
    template <uint32_t N>
    struct SBit {
        static_assert(N >= 1 && N <= 64, "SBit width must be 1-64");
        int64_t value{};

        SBit() noexcept = default;

        template <typename T>
        SBit(T v) noexcept : value(Normalize(static_cast<int64_t>(v))) {}

        template <typename T>
        SBit &operator=(T v) noexcept {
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
    template <uint32_t N>
    struct UBit {
        static_assert(N >= 1 && N <= 64, "UBit width must be 1-64");
        uint64_t value{};

        UBit() noexcept = default;

        template <typename T>
        UBit(T v) noexcept : value(Normalize(static_cast<uint64_t>(v))) {}

        template <typename T>
        UBit &operator=(T v) noexcept {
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
    class String;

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

            // Handle numeric conversions
            if constexpr (std::is_arithmetic_v<T>) {
                if (val.type() == typeid(double))
                    return static_cast<T>(std::any_cast<double>(val));
                if (val.type() == typeid(int64_t))
                    return static_cast<T>(std::any_cast<int64_t>(val));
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

    // Program state
    extern int32_t var_int32_console;
    extern int32_t var_int32_screen_hide_startup;
    extern int32_t var_int32_asserts;
    extern int32_t var_int32_vwatch;

    // Legacy compatibility globals
    extern uint8_t *var_uint8_ptr_mem_static_pointer;
    extern uint8_t *var_uint8_ptr_mem_static;
    extern uint8_t *var_uint8_ptr_mem_static_limit;
    extern uint32_t var_uint32_cmem_sp;
    extern int32_t var_int32_sub_gl_called;
    extern int32_t var_int32_close_program;
    extern uint32_t var_uint32_r;
    extern int64_t var_int64_exit_code;
    extern int32_t var_int32_stop_program;
    extern int32_t var_int32_new_error;
    extern int32_t var_int32_error_occurred;
    extern int32_t var_int32_error_goto_line;
    extern int32_t var_int32_error_handling;
    extern int32_t var_int32_error_err;
    extern int32_t var_int32_error_retry;

// Short alias for generated code compatibility
#define new_error var_int32_new_error

} // namespace QBC

#include "qbx_console.hpp"
#include "qbx_filesystem.hpp"
#include "qbx_graphics.hpp"
#include "qbx_legacy.hpp"
#include "qbx_math.hpp"
#include "qbx_memory.hpp"
#include "qbx_string.hpp"
#include "qbx_system.hpp"

namespace QBC {
    extern String var_string_error_handler_history;
}
