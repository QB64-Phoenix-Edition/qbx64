#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <variant>
#include <any>
#include <iostream>
#include "../raylib/include/raylib.h"

namespace qbx64 {

typedef struct type_mem_block {
    intptr_t offset;
    int64_t size;
    int32_t type;
    int64_t elementsize;
} type_mem_block;

// Forward declarations
class String;

// Modern Data Store for DATA/READ/RESTORE
class DataStore {
public:
    static void Add(std::any value);
    static void Restore(intptr_t index = 0);
    
    template<typename T>
    static T Read() {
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
            if (val.type() == typeid(double)) return static_cast<T>(std::any_cast<double>(val));
            if (val.type() == typeid(int64_t)) return static_cast<T>(std::any_cast<int64_t>(val));
        }

        return T{};
    }

    static size_t Size() { return m_data.size(); }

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
extern uint8_t* var_uint8_ptr_mem_static_pointer;
extern uint8_t* var_uint8_ptr_mem_static;
extern uint8_t* var_uint8_ptr_mem_static_limit;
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

} // namespace qbx64

#include "qbx_string.hpp"
#include "qbx_graphics.hpp"
#include "qbx_console.hpp"
#include "qbx_math.hpp"
#include "qbx_filesystem.hpp"
#include "qbx_memory.hpp"
#include "qbx_system.hpp"
#include "qbx_legacy.hpp"

namespace qbx64 {
    extern String var_string_error_handler_history;
}
