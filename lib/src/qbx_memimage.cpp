#include "qbx_memory.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace QBC {

    type_mem_block func__memimage(int32_t handle, int32_t flags) {
        TraceLog(LOG_INFO, "Runtime: func__memimage(%d, %d)", handle, flags);
        std::size_t size = 1280 * 720 * 4;
        void *ptr = std::malloc(size);
        if (ptr)
            std::memset(ptr, 0, size);
        return {reinterpret_cast<intptr_t>(ptr), static_cast<int64_t>(size), 0, 1};
    }

} // namespace QBC
