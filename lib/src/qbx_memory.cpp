#include "qbx_memory.hpp"
#include "../raylib/include/raylib.h"
#include <cstdlib>
#include <cstring>

namespace QBC {

    void sub_swap(void *a, void *b, size_t size) {
        if (!a || !b)
            return;
        char *ca = (char *)a;
        char *cb = (char *)b;
        for (size_t i = 0; i < size; ++i) {
            char tmp = ca[i];
            ca[i] = cb[i];
            cb[i] = tmp;
        }
    }

    type_mem_block func__memnew(intptr_t size) {
        TraceLog(LOG_INFO, "Runtime: func__memnew(%ld)", size);
        void *ptr = std::malloc((size_t)size);
        if (ptr)
            std::memset(ptr, 0, (size_t)size);
        return {(intptr_t)ptr, (int64_t)size, 0, 1};
    }

    void sub__memfree(type_mem_block *block) {
        if (block) {
            TraceLog(LOG_INFO, "Runtime: sub__memfree(offset=%ld)", block->offset);
            if (block->offset)
                std::free((void *)block->offset);
            block->offset = 0;
        }
    }

    type_mem_block func__memimage(int32_t handle, int32_t flags) {
        TraceLog(LOG_INFO, "Runtime: func__memimage(%d, %d)", handle, flags);
        size_t size = 1280 * 720 * 4;
        void *ptr = std::malloc(size);
        if (ptr)
            std::memset(ptr, 0, size);
        return {(intptr_t)ptr, (int64_t)size, 0, 1};
    }

    void *func__memget(type_mem_block *blk, intptr_t off, intptr_t bytes) {
        (void)blk;
        (void)bytes;
        return (void *)off;
    }

    void __qb64pe_memput(type_mem_block *blk, intptr_t off, void *src, intptr_t bytes) {
        (void)blk;
        if (off && src) {
            std::memcpy((void *)off, src, (size_t)bytes);
        }
    }

    void __qb64pe_memget_string(type_mem_block *blk, intptr_t off, DString &dst) {
        (void)blk;
        (void)off;
        (void)dst;
    }

    void __qb64pe_memput_string(type_mem_block *blk, intptr_t off, const DString &src) {
        (void)blk;
        if (off) {
            std::memcpy((void *)off, src.Data(), (size_t)src.Length());
        }
    }

} // namespace QBC
