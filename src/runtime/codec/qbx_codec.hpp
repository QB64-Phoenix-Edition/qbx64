#pragma once

#include "string/qbx_string.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace QBX {
    namespace Codec {

        DString Base64Encode(std::string_view input);
        DString Base64Decode(std::string_view input);
        DString Deflate(std::string_view input, std::optional<int32_t> level = std::nullopt);
        DString Inflate(std::string_view input);

        inline constexpr uint32_t Adler32(std::string_view input) {
            constexpr uint32_t ModAdler = 65521;
            uint32_t a = 1;
            uint32_t b = 0;
            for (char ch : input) {
                a = (a + static_cast<uint8_t>(ch)) % ModAdler;
                b = (b + a) % ModAdler;
            }
            return (b << 16) | a;
        }

        uint32_t Crc32(std::string_view input);
        DString Md5(std::string_view input);
        DString Sha1(std::string_view input);
        DString Sha256(std::string_view input);

        // Shared helper: format an array of 32-bit hash words as an upper-case
        // hex string.  MD5 produces little-endian words, so MD5 callers pass
        // littleEndian=true; SHA callers pass false.
        inline DString HashHex(const uint32_t *words, int wordCount, bool littleEndian) {
            static constexpr char kHexDigits[] = "0123456789ABCDEF";
            std::array<char, 65> buffer{}; // 8 words * 8 hex digits + NUL terminator
            char *out = buffer.data();
            for (int i = 0; i < wordCount; ++i) {
                const uint32_t word = words[i];
                for (int b = 0; b < 4; ++b) {
                    const uint32_t byte = littleEndian ? ((word >> (b * 8)) & 0xFFu) : ((word >> (24 - b * 8)) & 0xFFu);
                    *out++ = kHexDigits[(byte >> 4) & 0xF];
                    *out++ = kHexDigits[byte & 0xF];
                }
            }
            return DString(buffer.data(), static_cast<int64_t>(wordCount) * 8);
        }

    } // namespace Codec
} // namespace QBX
