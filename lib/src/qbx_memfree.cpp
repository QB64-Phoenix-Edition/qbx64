#include "qbx_memory.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>
#include <cstdlib>

namespace QBC {
    namespace Memory {

        void Free(type_mem_block *block) {
            if (block) {
                TraceLog(LOG_INFO, "Runtime: Memory::Free(offset=%ld)", block->offset);
                if (block->offset)
                    std::free(reinterpret_cast<void *>(block->offset));
                block->offset = 0;
            }
        }

    } // namespace Memory
} // namespace QBC
