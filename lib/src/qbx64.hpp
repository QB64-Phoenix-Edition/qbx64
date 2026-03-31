#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include "raylib.h"

namespace qbx64 {

// Core types
using Int8 = int8_t;
using UInt8 = uint8_t;
using Int16 = int16_t;
using UInt16 = uint16_t;
using Int32 = int32_t;
using UInt32 = uint32_t;
using Int64 = int64_t;
using UInt64 = uint64_t;
using Float32 = float;
using Float64 = double;
using Float128 = long double;
using Byte = uint8_t;
using Offset = intptr_t;
using UOffset = uintptr_t;

// Legacy compatibility types (will be removed eventually)
typedef struct qbs {
    uint8_t* chr;
    intptr_t len;
    int32_t fixed;
    int32_t static_mem;
    int32_t temp;
} qbs;

typedef struct mem_block {
    void* offset;
    intptr_t size;
    int32_t type;
    intptr_t elementsize;
} mem_block;

// Forward declarations
class String;

// Program state
extern Int32 console;
extern Int32 screen_hide_startup;
extern Int32 asserts;
extern Int32 vwatch;

} // namespace qbx64

// Legacy names in global namespace for now
using qbs = qbx64::qbs;
using mem_block = qbx64::mem_block;
using int32 = qbx64::Int32;
using uint32 = qbx64::UInt32;
using int64 = qbx64::Int64;
using uint64 = qbx64::UInt64;
using ptrszint = qbx64::Offset;
using uint8 = qbx64::UInt8;
