#pragma once

#include "qbx64.hpp"
#include <string_view>

namespace QBC {

    void sub_swap(void *a, void *b, size_t size);
    type_mem_block func__memnew(intptr_t size);
    void sub__memfree(type_mem_block *block);
    type_mem_block func__memimage(int32_t handle, int32_t flags = 0);
    void *func__memget(type_mem_block *blk, intptr_t off, intptr_t bytes);
    void __qb64pe_memput(type_mem_block *blk, intptr_t off, void *src, intptr_t bytes);
    void __qb64pe_memget_string(type_mem_block *blk, intptr_t off, DString &dst);
    void __qb64pe_memput_string(type_mem_block *blk, intptr_t off, std::string_view src);

} // namespace QBC
