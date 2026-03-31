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
#include "raylib.h"

namespace qbx64 {

// Core types
typedef int8_t Int8;
typedef uint8_t UInt8;
typedef int16_t Int16;
typedef uint16_t UInt16;
typedef int32_t Int32;
typedef uint32_t UInt32;
typedef int64_t Int64;
typedef uint64_t UInt64;
typedef float Float32;
typedef double Float64;
typedef long double Float128;
typedef uint8_t Byte;
typedef intptr_t Offset;
typedef uintptr_t UOffset;

// Legacy compatibility types (will be removed eventually)
typedef struct qbs {
    uint8_t* chr;
    intptr_t len;
    int32_t fixed;
    int32_t static_mem;
    int32_t temp;
    int32_t tmp; // Alias for temp
    int32_t readonly;
    int32_t cmem_descriptor;
} qbs;

typedef struct mem_lock {
    int32_t type;
} mem_lock;

extern mem_lock* mem_lock_tmp;
void new_mem_lock();
void free_mem_lock(mem_lock* lock);

typedef struct mem_block {
    void* offset;
    intptr_t size;
    int32_t type;
    intptr_t elementsize;
} mem_block;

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

        // Handle numeric conversions (e.g., double to int64_t)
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
extern int32_t console;
extern int32_t screen_hide_startup;
extern int32_t asserts;
extern int32_t vwatch;

// Legacy compatibility globals
extern uint8_t* mem_static_pointer;
extern uint8_t* mem_static;
extern uint8_t* mem_static_limit;
extern uint32_t cmem_sp;
extern int32_t sub_gl_called;
extern int32_t close_program;
extern uint32_t r;
extern int64_t exit_code;
extern int32_t stop_program;
extern int32_t new_error;
extern qbs* error_handler_history;
extern int32_t error_occurred;
extern int32_t error_goto_line;
extern int32_t error_handling;
extern int32_t error_err;
extern int32_t error_retry;

} // namespace qbx64

#include "qbx_legacy.hpp"

// Legacy names in global namespace for now
using int32 = int32_t;
using uint32 = uint32_t;
using int64 = int64_t;
using uint64 = uint64_t;
using ptrszint = intptr_t;
using uint8 = uint8_t;
