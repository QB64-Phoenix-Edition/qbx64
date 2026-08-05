#include "qbx_memory.hpp"

#include <cstdlib>
#include <cstring>

namespace QBC {

    void __qb64pe_memput(type_mem_block *blk, intptr_t off, void *src, intptr_t bytes) {
        (void)blk;
        if (off && src) {
            std::memcpy(reinterpret_cast<void *>(off), src, static_cast<std::size_t>(bytes));
        }
    }

} // namespace QBC
