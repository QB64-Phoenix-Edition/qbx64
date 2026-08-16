#pragma once

#include "qbx.hpp"

namespace QBX {
    namespace Memory {

        type_mem_block ImageBlock(int64_t handle, int32_t flags = 0);
        type_mem_block New(int64_t size);
        void Free(const type_mem_block &m);

    } // namespace Memory
} // namespace QBX
