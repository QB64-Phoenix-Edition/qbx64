#pragma once

#include "qbx64.hpp"
#include <string_view>

namespace QBC {
    namespace Memory {

        void Swap(void *a, void *b, std::size_t size);
        type_mem_block NewBlock(intptr_t size);
        void Free(type_mem_block *block);
        type_mem_block ImageBlock(int64_t handle, int32_t flags = 0);
        void *Get(type_mem_block *blk, intptr_t off, intptr_t bytes);
        void Put(type_mem_block *blk, intptr_t off, void *src, intptr_t bytes);
        void ReadString(type_mem_block *blk, intptr_t off, DString &dst);
        void WriteString(type_mem_block *blk, intptr_t off, std::string_view src);

    } // namespace Memory
} // namespace QBC
