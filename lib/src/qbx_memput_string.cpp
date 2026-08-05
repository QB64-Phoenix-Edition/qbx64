#include "qbx_memory.hpp"

#include <cstdlib>
#include <cstring>
#include <string_view>

namespace QBC {

    void __qb64pe_memput_string(type_mem_block *blk, intptr_t off, std::string_view src) {
        (void)blk;
        if (off) {
            std::memcpy(reinterpret_cast<void *>(off), src.data(), src.size());
        }
    }

} // namespace QBC
