#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace {

    QBX::DString DecompressRaw(std::string_view input) {
        if (input.empty()) {
            return QBX::DString();
        }

        SetTraceLogLevel(LOG_ERROR);
        int32_t raylibSize = 0;
        unsigned char *raylibDecompressed = DecompressData(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &raylibSize);
        SetTraceLogLevel(LOG_INFO);

        if (!raylibDecompressed || raylibSize <= 0) {
            if (raylibDecompressed) {
                MemFree(raylibDecompressed);
            }
            return QBX::DString();
        }

        QBX::DString result(reinterpret_cast<const char *>(raylibDecompressed), static_cast<int64_t>(raylibSize));
        MemFree(raylibDecompressed);
        return result;
    }

    uint32_t ReadBigEndianUint32(std::string_view input, std::size_t offset) {
        return (static_cast<uint32_t>(static_cast<uint8_t>(input[offset])) << 24) | (static_cast<uint32_t>(static_cast<uint8_t>(input[offset + 1])) << 16) |
               (static_cast<uint32_t>(static_cast<uint8_t>(input[offset + 2])) << 8) | static_cast<uint32_t>(static_cast<uint8_t>(input[offset + 3]));
    }

} // namespace

namespace QBX {
    namespace Codec {

        DString Inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg) {
            (void)originalSize;
            (void)hasOriginalSizeArg; // Raylib's DecompressData does not accept an output-size hint.

            if (input.empty()) {
                return DString();
            }

            // Try interpreting the input as a zlib (RFC 1950) stream.
            if (input.size() >= 2) {
                uint8_t cmf = static_cast<uint8_t>(input[0]);
                uint8_t flg = static_cast<uint8_t>(input[1]);

                // CM must be 8 (DEFLATE) and the FCHECK must be valid.
                if ((cmf & 0x0FU) == 8U && ((cmf >> 4) <= 7) && ((cmf * 256U + flg) % 31U) == 0U) {
                    std::size_t headerSize = 2;
                    if ((flg & 0x20U) != 0) {
                        // FDICT set: a 4-byte dictionary identifier follows the header.
                        if (input.size() < 6) {
                            return DString();
                        }
                        headerSize += 4;
                    }

                    if (input.size() >= headerSize + 4) {
                        std::string_view rawData(input.data() + headerSize, input.size() - headerSize - 4);
                        DString decompressed = DecompressRaw(rawData);

                        if (decompressed.Length() > 0) {
                            uint32_t expectedAdler = ReadBigEndianUint32(input, input.size() - 4);
                            if (Adler32(decompressed) == expectedAdler) {
                                return decompressed;
                            }
                        }
                    }
                }
            }

            // Fall back to treating the whole input as a raw DEFLATE stream.
            return DecompressRaw(input);
        }

    } // namespace Codec
} // namespace QBX
