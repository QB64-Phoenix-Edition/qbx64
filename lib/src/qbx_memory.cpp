#include "qbx_memory.hpp"
#include "qbx_error.hpp"

#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>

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
            if (address < 0x10000) {
                Error::Raise(Error::Code::FeatureRemoved);
                return 0;
            }
            return *reinterpret_cast<const uint8_t *>(address);
        }

        void Poke(uintptr_t address, uint8_t value) {
            if (address < 0x10000) {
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
