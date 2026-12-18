// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_memory.hpp"
#include "diagnostics/qbx_error.hpp"
#include "math/qbx_math.hpp"

#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <mutex>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace QBX {
    namespace Memory {

        namespace {

            constexpr uint64_t lastStateValue = static_cast<uint64_t>(MemBlockState::Freed);
            constexpr int32_t byteViewType = 1 << 14;
            constexpr int32_t allocatedBlockType = 1;

            struct LifetimeRegistry {
                std::mutex mutex;
                uint64_t lastId = lastStateValue;
                std::unordered_map<uint64_t, std::shared_ptr<void>> live;
            };

            struct BlockLifetime {
                MemBlockState state;
                std::shared_ptr<void> allocation;
            };

            LifetimeRegistry &Registry() {
                static LifetimeRegistry registry;
                return registry;
            }

            [[nodiscard]] bool HasRegisteredLifetime(const type_mem_block &m) noexcept {
                return m.lifetime > lastStateValue;
            }

            [[nodiscard]] bool HasAddress(const type_mem_block &m) noexcept {
                return m.offset != 0 || (m.size == 0 && HasRegisteredLifetime(m));
            }

            [[nodiscard]] type_mem_block InvalidBlock(Error::Code error, bool checking) {
                if (checking) {
                    Error::Raise(error);
                }
                return {};
            }

            [[nodiscard]] type_mem_block RegisterBlock(type_mem_block m, void *ownedStorage, bool checking) {
                try {
                    std::shared_ptr<void> allocation;
                    if (ownedStorage) {
                        allocation.reset(ownedStorage, std::free);
                    }
                    auto &registry = Registry();
                    std::lock_guard lock(registry.mutex);
                    // Reusing an ID would revive copies of a released descriptor.
                    if (registry.lastId < std::numeric_limits<uint64_t>::max()) {
                        m.lifetime = ++registry.lastId;
                        registry.live.emplace(m.lifetime, std::move(allocation));
                        return m;
                    }
                } catch (const std::bad_alloc &) {
                    // The allocation's owner releases the bytes if registration fails.
                }
                return InvalidBlock(Error::Code::OutOfMemory, checking);
            }

            [[nodiscard]] BlockLifetime GetLifetime(const type_mem_block &m) {
                if (!HasRegisteredLifetime(m)) {
                    return {static_cast<MemBlockState>(m.lifetime), {}};
                }
                auto &registry = Registry();
                std::lock_guard lock(registry.mutex);
                const auto found = registry.live.find(m.lifetime);
                if (found == registry.live.end()) {
                    return {MemBlockState::Freed, {}};
                }
                return {MemBlockState::Active, found->second};
            }

            [[nodiscard]] bool IsRangeWithinBlock(const type_mem_block &m, intptr_t offset, int64_t byteSize) noexcept {
                if (!HasAddress(m) || m.size < 0 || byteSize < 0) {
                    return false;
                }
                const uintptr_t base = static_cast<uintptr_t>(m.offset);
                const uintptr_t addr = static_cast<uintptr_t>(offset);
                if (addr < base) {
                    return false;
                }
                const uint64_t delta = static_cast<uint64_t>(addr - base);
                const uint64_t blockSize = static_cast<uint64_t>(m.size);
                const uint64_t accessSize = static_cast<uint64_t>(byteSize);
                return delta <= blockSize && accessSize <= (blockSize - delta);
            }

            [[nodiscard]] constexpr bool IsLegacyDosOffset(uintptr_t address) noexcept {
                constexpr auto maxOffset = std::numeric_limits<uint16_t>::max();
                constexpr auto firstSignExtendedOffset = static_cast<uintptr_t>(std::numeric_limits<int16_t>::min());
                return address <= maxOffset || address >= firstSignExtendedOffset;
            }

        } // namespace

        type_mem_block New(int64_t size, bool checking) {
            if (size < 0) {
                return InvalidBlock(Error::Code::InvalidSize, checking);
            }
            const std::size_t allocSize = size > 0 ? static_cast<std::size_t>(size) : 1;
            void *p = std::malloc(allocSize);
            if (!p) {
                return {};
            }
            std::memset(p, 0, allocSize);
            return RegisterBlock(MakeBlock(reinterpret_cast<intptr_t>(p), size, 1, allocatedBlockType), p, checking);
        }

        type_mem_block FromAddress(uintptr_t address, int64_t size, bool checking) {
            if (size < 0) {
                return InvalidBlock(Error::Code::InvalidSize, checking);
            }
            if (size > 0 && (address == 0 || static_cast<uint64_t>(size - 1) > std::numeric_limits<uintptr_t>::max() - address)) {
                return InvalidBlock(Error::Code::MemoryRegionOutOfRange, checking);
            }
            auto m = MakeBlock(static_cast<intptr_t>(address), size, 1, byteViewType);
            m.image = -1;
            return RegisterBlock(m, nullptr, checking);
        }

        type_mem_block FromAddress(uintptr_t address, uint64_t size, bool checking) {
            if (size > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
                return InvalidBlock(Error::Code::Overflow, checking);
            }
            return FromAddress(address, static_cast<int64_t>(size), checking);
        }

        type_mem_block FromAddress(uintptr_t address, long double size, bool checking) {
            constexpr auto limit = static_cast<long double>(uint64_t{1} << std::numeric_limits<int64_t>::digits);
            const auto rounded = Math::Round(size);
            if (!(rounded >= -limit && rounded < limit)) {
                return InvalidBlock(Error::Code::Overflow, checking);
            }
            return FromAddress(address, static_cast<int64_t>(rounded), checking);
        }

        QBBool Exists(const type_mem_block &m) noexcept {
            return ToQBBool(HasAddress(m) && GetLifetime(m).state == MemBlockState::Active);
        }

        void Free(type_mem_block &m, bool checking) {
            MemBlockState state;
            if (HasRegisteredLifetime(m)) {
                auto &registry = Registry();
                std::lock_guard lock(registry.mutex);
                state = registry.live.erase(m.lifetime) ? MemBlockState::Active : MemBlockState::Freed;
            } else {
                state = static_cast<MemBlockState>(m.lifetime);
            }

            if (state == MemBlockState::Uninitialized) {
                if (checking) {
                    Error::Raise(Error::Code::MemoryNotInitialized);
                }
                return;
            }
            if (state == MemBlockState::Freed) {
                if (checking) {
                    Error::Raise(Error::Code::MemoryAlreadyFreed);
                }
                return;
            }
            m = {};
            m.lifetime = static_cast<uint64_t>(MemBlockState::Freed);
        }

        bool ValidateAccess(const type_mem_block &m, intptr_t offset, int64_t byteSize) {
            return AcquireAccess(m, offset, byteSize).has_value();
        }

        std::optional<std::shared_ptr<void>> AcquireAccess(const type_mem_block &m, intptr_t offset, int64_t byteSize) {
            auto lifetime = GetLifetime(m);
            if (lifetime.state == MemBlockState::Uninitialized) {
                Error::Raise(Error::Code::MemoryNotInitialized);
                return std::nullopt;
            }
            if (lifetime.state == MemBlockState::Freed) {
                Error::Raise(Error::Code::MemoryHasBeenFreed);
                return std::nullopt;
            }
            if (byteSize < 0) {
                Error::Raise(Error::Code::InvalidSize);
                return std::nullopt;
            }
            if (!IsRangeWithinBlock(m, offset, byteSize)) {
                Error::Raise(Error::Code::MemoryRegionOutOfRange);
                return std::nullopt;
            }
            return std::move(lifetime.allocation);
        }

        void Copy(intptr_t srcOffset, int64_t size, intptr_t dstOffset) {
            if (srcOffset && dstOffset && size > 0) {
                std::memmove(reinterpret_cast<void *>(static_cast<uintptr_t>(dstOffset)), reinterpret_cast<const void *>(static_cast<uintptr_t>(srcOffset)),
                             static_cast<std::size_t>(size));
            }
        }

        void CopyChecked(const type_mem_block &srcBlock, intptr_t srcOffset, int64_t size, const type_mem_block &dstBlock, intptr_t dstOffset) {
            const auto srcLifetime = GetLifetime(srcBlock);
            const auto dstLifetime = GetLifetime(dstBlock);
            const bool srcUninit = srcLifetime.state == MemBlockState::Uninitialized;
            const bool dstUninit = dstLifetime.state == MemBlockState::Uninitialized;
            if (srcUninit && dstUninit) {
                Error::Raise(Error::Code::SourceAndDestinationMemoryNotInitialized);
                return;
            }
            if (srcUninit) {
                Error::Raise(Error::Code::SourceMemoryNotInitialized);
                return;
            }
            if (dstUninit) {
                Error::Raise(Error::Code::DestinationMemoryNotInitialized);
                return;
            }

            const bool srcFreed = srcLifetime.state == MemBlockState::Freed;
            const bool dstFreed = dstLifetime.state == MemBlockState::Freed;
            if (srcFreed && dstFreed) {
                Error::Raise(Error::Code::SourceAndDestinationMemoryHaveBeenFreed);
                return;
            }
            if (srcFreed) {
                Error::Raise(Error::Code::SourceMemoryHasBeenFreed);
                return;
            }
            if (dstFreed) {
                Error::Raise(Error::Code::DestinationMemoryHasBeenFreed);
                return;
            }

            if (size < 0) {
                Error::Raise(Error::Code::InvalidSize);
                return;
            }

            const bool srcOk = IsRangeWithinBlock(srcBlock, srcOffset, size);
            const bool dstOk = IsRangeWithinBlock(dstBlock, dstOffset, size);
            if (!srcOk && !dstOk) {
                Error::Raise(Error::Code::SourceAndDestinationMemoryRegionsOutOfRange);
                return;
            }
            if (!srcOk) {
                Error::Raise(Error::Code::SourceMemoryRegionOutOfRange);
                return;
            }
            if (!dstOk) {
                Error::Raise(Error::Code::DestinationMemoryRegionOutOfRange);
                return;
            }

            Copy(srcOffset, size, dstOffset);
        }

        void Fill(intptr_t offset, int64_t totalSize, const void *pattern, int64_t patternSize) {
            if (!offset || totalSize <= 0 || !pattern || patternSize <= 0) {
                return;
            }
            uint8_t *dst = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(offset));
            if (patternSize == 1) {
                std::memset(dst, *reinterpret_cast<const uint8_t *>(pattern), static_cast<std::size_t>(totalSize));
                return;
            }
            int64_t filled = 0;
            while (filled + patternSize <= totalSize) {
                std::memcpy(dst + filled, pattern, static_cast<std::size_t>(patternSize));
                filled += patternSize;
            }
            if (filled < totalSize) {
                std::memcpy(dst + filled, pattern, static_cast<std::size_t>(totalSize - filled));
            }
        }

        uint8_t Peek(uintptr_t address) {
            if (IsLegacyDosOffset(address)) {
                Error::Raise(Error::Code::FeatureRemoved);
                return 0;
            }
            return *reinterpret_cast<const uint8_t *>(address);
        }

        void Poke(uintptr_t address, uint8_t value) {
            if (IsLegacyDosOffset(address)) {
                Error::Raise(Error::Code::FeatureRemoved);
                return;
            }
            *reinterpret_cast<uint8_t *>(address) = value;
        }

        DString VarPtrString(const void *ptr, char typeCode) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "\x01VAR:%c:%016" PRIxPTR ";", typeCode, reinterpret_cast<uintptr_t>(ptr));
            return DString(buf);
        }

        bool TryUnpackVarPtr(std::string_view sv, size_t &pos, double &outNum, const DString *&outStr) {
            outNum = 0.0;
            outStr = nullptr;
            // Expected format: \x01VAR:<type>:<16-hex>; (24 chars)
            if (pos + 24 > sv.size()) {
                return false;
            }
            if (sv[pos] != '\x01' || sv.substr(pos + 1, 4) != "VAR:" || sv[pos + 6] != ':' || sv[pos + 23] != ';') {
                return false;
            }
            char typeCode = sv[pos + 5];
            uintptr_t ptrVal = 0;
            for (size_t k = 0; k < 16; ++k) {
                char ch = sv[pos + 7 + k];
                uintptr_t digit = 0;
                if (ch >= '0' && ch <= '9') {
                    digit = static_cast<uintptr_t>(ch - '0');
                } else if (ch >= 'a' && ch <= 'f') {
                    digit = static_cast<uintptr_t>(ch - 'a' + 10);
                } else if (ch >= 'A' && ch <= 'F') {
                    digit = static_cast<uintptr_t>(ch - 'A' + 10);
                } else {
                    return false;
                }
                ptrVal = (ptrVal << 4) | digit;
            }
            if (ptrVal < 0x10000) {
                return false;
            }
            const void *rawPtr = reinterpret_cast<const void *>(ptrVal);
            switch (typeCode) {
            case 'I':
                outNum = static_cast<double>(*reinterpret_cast<const int16_t *>(rawPtr));
                break;
            case 'L':
                outNum = static_cast<double>(*reinterpret_cast<const int32_t *>(rawPtr));
                break;
            case 'Q':
                outNum = static_cast<double>(*reinterpret_cast<const int64_t *>(rawPtr));
                break;
            case 'S':
                outNum = static_cast<double>(*reinterpret_cast<const float *>(rawPtr));
                break;
            case 'D':
                outNum = *reinterpret_cast<const double *>(rawPtr);
                break;
            case 'B':
                outNum = static_cast<double>(*reinterpret_cast<const int8_t *>(rawPtr));
                break;
            case 'T':
                outStr = reinterpret_cast<const DString *>(rawPtr);
                break;
            default:
                return false;
            }
            pos += 24;
            return true;
        }

    } // namespace Memory
} // namespace QBX
