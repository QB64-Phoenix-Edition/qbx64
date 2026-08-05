#include "qbx_memory.hpp"

#include <cstdint>

namespace QBC {

    void *func__memget(type_mem_block *blk, intptr_t off, intptr_t bytes) {
        (void)blk;
        (void)bytes;
        return reinterpret_cast<void *>(off);
    }

} // namespace QBC
