#pragma once

#include "qbx.hpp"

namespace QBX {
    namespace Memory {

        type_mem_block ImageBlock(int64_t handle, int32_t flags = 0);
        type_mem_block New(int64_t size);
        void Free(const type_mem_block &m);

        uint8_t Peek(uintptr_t address);
        void Poke(uintptr_t address, uint8_t value);

        DString VarPtrString(const void *ptr, char typeCode);
        bool TryUnpackVarPtr(std::string_view sv, size_t &pos, double &outNum, const DString *&outStr);

    } // namespace Memory
} // namespace QBX
