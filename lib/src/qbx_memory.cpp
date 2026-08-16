#include "qbx_memory.hpp"

#include <cstdlib>
#include <cstring>

namespace QBX {
    namespace Memory {

        type_mem_block New(int64_t size) {
            type_mem_block m{};
            if (size > 0) {
                void *p = std::malloc(static_cast<std::size_t>(size));
                if (p) {
                    std::memset(p, 0, static_cast<std::size_t>(size));
                }
                m.offset = reinterpret_cast<intptr_t>(p);
                m.size = size;
                m.elementsize = 1;
                m.type = 1; // private marker: heap-allocated by _MEMNEW
            }
            return m;
        }

        void Free(const type_mem_block &m) {
            // Only free blocks allocated by _MEMNEW. Image/variable descriptors
            // are references and must not release their backing storage.
            if (m.type == 1 && m.offset != 0) {
                std::free(reinterpret_cast<void *>(m.offset));
            }
        }

    } // namespace Memory
} // namespace QBX
