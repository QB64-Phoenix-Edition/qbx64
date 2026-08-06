#include "qbx_memory.hpp"

#include <cstdint>

namespace QBC {
    namespace Memory {

        void *Get(type_mem_block *blk, intptr_t off, intptr_t bytes) {
            (void)blk;
            (void)bytes;
            return reinterpret_cast<void *>(off);
        }

    } // namespace Memory
} // namespace QBC
