#pragma once

#include "qbx.hpp"

#include <cstdint>
#include <cstring>
#include <string_view>
#include <type_traits>

namespace QBX {
    namespace Memory {

        type_mem_block ImageBlock(int64_t handle, int32_t flags = 0);
        type_mem_block New(int64_t size);
        void Free(const type_mem_block &m);

        inline type_mem_block MakeBlock(intptr_t offset, int64_t size, int64_t elementSize, int32_t type = 0) {
            type_mem_block m{};
            m.offset = offset;
            m.size = size;
            m.elementsize = elementSize;
            m.type = type;
            return m;
        }

        void Fill(intptr_t offset, int64_t totalSize, const void *pattern, int64_t patternSize);

        template <typename T> inline void Fill(intptr_t offset, int64_t totalSize, const T &val) {
            if constexpr (std::is_integral_v<T> && sizeof(T) == 1) {
                if (offset && totalSize > 0) {
                    std::memset(reinterpret_cast<void *>(static_cast<uintptr_t>(offset)), static_cast<uint8_t>(val), static_cast<std::size_t>(totalSize));
                }
            } else {
                Fill(offset, totalSize, &val, static_cast<int64_t>(sizeof(T)));
            }
        }

        template <typename T> inline T Get(intptr_t offset) {
            T val{};
            if (offset) {
                std::memcpy(&val, reinterpret_cast<const void *>(static_cast<uintptr_t>(offset)), sizeof(T));
            }
            return val;
        }

        inline void Get(intptr_t offset, void *dest, int64_t size) {
            if (offset && dest && size > 0) {
                std::memcpy(dest, reinterpret_cast<const void *>(static_cast<uintptr_t>(offset)), static_cast<std::size_t>(size));
            }
        }

        inline void Put(intptr_t offset, const void *src, int64_t size) {
            if (offset && src && size > 0) {
                std::memcpy(reinterpret_cast<void *>(static_cast<uintptr_t>(offset)), src, static_cast<std::size_t>(size));
            }
        }

        template <typename T> inline void Put(intptr_t offset, const T &src) {
            if (offset) {
                std::memcpy(reinterpret_cast<void *>(static_cast<uintptr_t>(offset)), &src, sizeof(T));
            }
        }

        uint8_t Peek(uintptr_t address);
        void Poke(uintptr_t address, uint8_t value);

        DString VarPtrString(const void *ptr, char typeCode);
        bool TryUnpackVarPtr(std::string_view sv, size_t &pos, double &outNum, const DString *&outStr);

    } // namespace Memory
} // namespace QBX
