#include "qbx_memory.hpp"

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace QBC {
    namespace Memory {

        void Put(type_mem_block *blk, intptr_t off, void *src, intptr_t bytes) {
            (void)blk;
            if (off && src) {
                std::memcpy(reinterpret_cast<void *>(off), src, static_cast<std::size_t>(bytes));
            }
        }

    } // namespace Memory
} // namespace QBC
