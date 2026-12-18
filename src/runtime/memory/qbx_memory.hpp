#pragma once

#include "qbx.hpp"
#include "math/qbx_boolean.hpp"

#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>

namespace QBX {
    namespace Memory {

        type_mem_block ImageBlock(int64_t handle, int32_t flags = 0);
        type_mem_block New(int64_t size, bool checking = false);
        type_mem_block FromAddress(uintptr_t address, int64_t size, bool checking);
        type_mem_block FromAddress(uintptr_t address, uint64_t size, bool checking);
        type_mem_block FromAddress(uintptr_t address, long double size, bool checking);
        void Free(type_mem_block &m, bool checking = false);

        [[nodiscard]] QBBool Exists(const type_mem_block &m) noexcept;

        [[nodiscard]] bool ValidateAccess(const type_mem_block &m, intptr_t offset, int64_t byteSize);
        // An engaged result validates the access and keeps any owned storage alive until the operation completes.
        [[nodiscard]] std::optional<std::shared_ptr<void>> AcquireAccess(const type_mem_block &m, intptr_t offset, int64_t byteSize);

        inline type_mem_block MakeBlock(intptr_t offset, int64_t size, int64_t elementSize, int32_t type = 0) {
            type_mem_block m{};
            m.offset = offset;
            m.size = size;
            m.elementsize = elementSize;
            m.type = type;
            m.lifetime = static_cast<uint64_t>((offset != 0 && size >= 0) ? MemBlockState::Active : MemBlockState::Uninitialized);
            return m;
        }

        void Copy(intptr_t srcOffset, int64_t size, intptr_t dstOffset);
        void CopyChecked(const type_mem_block &srcBlock, intptr_t srcOffset, int64_t size, const type_mem_block &dstBlock, intptr_t dstOffset);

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

        inline void FillChecked(const type_mem_block &m, intptr_t offset, int64_t totalSize, const void *pattern, int64_t patternSize) {
            if (const auto access = AcquireAccess(m, offset, totalSize)) {
                Fill(offset, totalSize, pattern, patternSize);
            }
        }

        template <typename T> inline void FillChecked(const type_mem_block &m, intptr_t offset, int64_t totalSize, const T &val) {
            if (const auto access = AcquireAccess(m, offset, totalSize)) {
                Fill(offset, totalSize, val);
            }
        }

        template <typename T> inline T Get(intptr_t offset) {
            T val{};
            if (offset) {
                std::memcpy(&val, reinterpret_cast<const void *>(static_cast<uintptr_t>(offset)), sizeof(T));
            }
            return val;
        }

        template <typename T> inline T GetChecked(const type_mem_block &m, intptr_t offset) {
            T val{};
            if (const auto access = AcquireAccess(m, offset, static_cast<int64_t>(sizeof(T)))) {
                std::memcpy(&val, reinterpret_cast<const void *>(static_cast<uintptr_t>(offset)), sizeof(T));
            }
            return val;
        }

        inline void Get(intptr_t offset, void *dest, int64_t size) {
            if (offset && dest && size > 0) {
                std::memcpy(dest, reinterpret_cast<const void *>(static_cast<uintptr_t>(offset)), static_cast<std::size_t>(size));
            }
        }

        inline void GetChecked(const type_mem_block &m, intptr_t offset, void *dest, int64_t size) {
            if (const auto access = AcquireAccess(m, offset, size)) {
                Get(offset, dest, size);
            }
        }

        template <std::size_t N> inline void GetChecked(const type_mem_block &m, intptr_t offset, FString<N> &dest) {
            if (const auto access = AcquireAccess(m, offset, static_cast<int64_t>(N))) {
                dest = std::string_view(reinterpret_cast<const char *>(static_cast<uintptr_t>(offset)), N);
            }
        }

        inline void GetChecked(const type_mem_block &m, intptr_t offset, DString &dest) {
            const int64_t len = static_cast<int64_t>(dest.Length());
            if (const auto access = AcquireAccess(m, offset, len); access && len > 0) {
                dest = DString(reinterpret_cast<const char *>(static_cast<uintptr_t>(offset)), static_cast<std::size_t>(len));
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

        inline void PutChecked(const type_mem_block &m, intptr_t offset, const void *src, int64_t size) {
            if (const auto access = AcquireAccess(m, offset, size)) {
                Put(offset, src, size);
            }
        }

        template <typename T> inline void PutChecked(const type_mem_block &m, intptr_t offset, const T &src) {
            if (const auto access = AcquireAccess(m, offset, static_cast<int64_t>(sizeof(T)))) {
                Put(offset, src);
            }
        }

        uint8_t Peek(uintptr_t address);
        void Poke(uintptr_t address, uint8_t value);

        DString VarPtrString(const void *ptr, char typeCode);
        bool TryUnpackVarPtr(std::string_view sv, size_t &pos, double &outNum, const DString *&outStr);

    } // namespace Memory
} // namespace QBX
