#include "qbx_memory.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace QBC {
    namespace Memory {

        type_mem_block NewBlock(intptr_t size) {
            TraceLog(LOG_INFO, "Runtime: Memory::NewBlock(%ld)", size);
            void *ptr = std::malloc(static_cast<std::size_t>(size));
            if (ptr)
                std::memset(ptr, 0, static_cast<std::size_t>(size));
            return {static_cast<intptr_t>(reinterpret_cast<uintptr_t>(ptr)), static_cast<int64_t>(size), 0, 1};
        }

    } // namespace Memory
} // namespace QBC
