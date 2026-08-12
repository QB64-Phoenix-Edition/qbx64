#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <algorithm>
#include <cstdint>
#include <string>

namespace {

    // Build a raw DEFLATE stream using only stored (uncompressed) blocks.
    // This is a valid DEFLATE stream, and for small inputs it can be smaller
    // than the Huffman-coded stream produced by Raylib's CompressData.
    std::string RawDeflateStoredBlocks(std::string_view input) {
        std::string out;
        constexpr std::size_t maxBlock = 65535;
        std::size_t offset = 0;

        while (offset < input.size()) {
            std::size_t blockLen = std::min(maxBlock, input.size() - offset);
            bool isLast = (offset + blockLen == input.size());

            // BFINAL (1 bit) + BTYPE=00 (2 bits) + padding to byte boundary.
            out.push_back(isLast ? static_cast<char>(0x01) : static_cast<char>(0x00));

            // LEN, then its one's complement NLEN, both little-endian 16-bit.
            out.push_back(static_cast<char>(blockLen & 0xFF));
            out.push_back(static_cast<char>((blockLen >> 8) & 0xFF));
            uint32_t nlen = (~static_cast<uint32_t>(blockLen)) & 0xFFFF;
            out.push_back(static_cast<char>(nlen & 0xFF));
            out.push_back(static_cast<char>((nlen >> 8) & 0xFF));

            out.append(input.data() + offset, blockLen);
            offset += blockLen;
        }

        return out;
    }

} // namespace

namespace QBX {
    namespace Codec {

        DString Deflate(std::string_view input, int32_t level, int32_t hasLevelArg) {
            (void)hasLevelArg; // Raylib's CompressData does not expose level control.

            if (input.empty()) {
                return DString();
            }

            // Build a candidate uncompressed stream.
            std::string stored = RawDeflateStoredBlocks(input);

            // Build a candidate compressed stream with Raylib.
            SetTraceLogLevel(LOG_ERROR);
            int32_t raylibSize = 0;
            unsigned char *raylibCompressed = CompressData(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &raylibSize);
            SetTraceLogLevel(LOG_INFO);

            std::string compressed;
            if (raylibCompressed && raylibSize > 0) {
                compressed.assign(reinterpret_cast<const char *>(raylibCompressed), static_cast<std::size_t>(raylibSize));
                MemFree(raylibCompressed);
            } else if (raylibCompressed) {
                MemFree(raylibCompressed);
            }

            const std::string &raw = (!compressed.empty() && compressed.size() < stored.size()) ? compressed : stored;

            // Wrap the raw DEFLATE stream in a zlib (RFC 1950) envelope.
            // CMF=0x78 (CM=8, CINFO=7).  FLG depends on the requested level hint.
            uint8_t flg = 0x9C; // FLEVEL=2 (default)
            if (hasLevelArg) {
                if (level <= 0) {
                    flg = 0x01; // FLEVEL=0
                } else if (level <= 3) {
                    flg = 0x5E; // FLEVEL=1
                } else if (level <= 6) {
                    flg = 0x9C; // FLEVEL=2
                } else {
                    flg = 0xDA; // FLEVEL=3
                }
            }

            uint32_t adler = Adler32(input);
            std::string wrapped;
            wrapped.reserve(2 + raw.size() + 4);
            wrapped.push_back(static_cast<char>(0x78));
            wrapped.push_back(static_cast<char>(flg));
            wrapped.append(raw);
            wrapped.push_back(static_cast<char>((adler >> 24) & 0xFF));
            wrapped.push_back(static_cast<char>((adler >> 16) & 0xFF));
            wrapped.push_back(static_cast<char>((adler >> 8) & 0xFF));
            wrapped.push_back(static_cast<char>(adler & 0xFF));

            return DString(wrapped);
        }

    } // namespace Codec
} // namespace QBX
