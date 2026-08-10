#pragma once

#include "qbx_string.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace QBX {
    namespace Codec {

        DString Base64Encode(std::string_view input);
        DString Base64Decode(std::string_view input);
        DString Deflate(std::string_view input, int32_t level, int32_t hasLevelArg);
        DString Inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg);

        uint32_t Adler32(std::string_view input);
        uint32_t Crc32(std::string_view input);
        DString Md5(std::string_view input);
        DString Sha1(std::string_view input);
        DString Sha256(std::string_view input);

        // Shared helper: format an array of 32-bit hash words as an upper-case
        // hex string.  Raylib stores MD5 words little-endian, so MD5 callers
        // pass littleEndian=true; SHA callers pass false because the words are
        // already big-endian on this platform.
        inline DString HashHex(const unsigned int *words, int wordCount, bool littleEndian) {
            static constexpr char kHexDigits[] = "0123456789ABCDEF";
            std::array<char, 65> buffer{}; // 8 words * 8 hex digits + NUL terminator
            char *out = buffer.data();
            for (int i = 0; i < wordCount; ++i) {
                const unsigned int word = words[i];
                for (int b = 0; b < 4; ++b) {
                    const unsigned int byte = littleEndian ? ((word >> (b * 8)) & 0xFFu) : ((word >> (24 - b * 8)) & 0xFFu);
                    *out++ = kHexDigits[(byte >> 4) & 0xF];
                    *out++ = kHexDigits[byte & 0xF];
                }
            }
            return DString(buffer.data(), static_cast<int64_t>(wordCount) * 8);
        }

    } // namespace Codec
} // namespace QBX
