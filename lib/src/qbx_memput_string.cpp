#include "qbx_memory.hpp"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string_view>

namespace QBC {
    namespace Memory {

        void WriteString(type_mem_block *blk, intptr_t off, std::string_view src) {
            (void)blk;
            if (off) {
                std::memcpy(reinterpret_cast<void *>(off), src.data(), src.size());
            }
        }

    } // namespace Memory
} // namespace QBC
