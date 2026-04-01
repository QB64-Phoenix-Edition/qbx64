#pragma once

#include "qbx64.hpp"

namespace qbx64 {

mem_block func__memnew(intptr_t size);
void sub__memfree(mem_block* block);
mem_block func__memimage(int32_t handle, int32_t flags = 0);
void* func__memget(mem_block* blk, intptr_t off, intptr_t bytes);
void __qb64pe_memput(mem_block* blk, intptr_t off, void* src, intptr_t bytes);
void __qb64pe_memget_string(mem_block* blk, intptr_t off, String& dst);
void __qb64pe_memput_string(mem_block* blk, intptr_t off, const String& src);

} // namespace qbx64
