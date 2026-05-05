#include "qbx_codec.hpp"

#include "../raylib/include/raylib.h"

#include <string>

namespace QBC {

    DString func__base64encode(std::string_view input) {
        int32_t outputSize = 0;
        char *encoded = EncodeDataBase64(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &outputSize);
        if (!encoded || outputSize <= 0) {
            if (encoded) {
                MemFree(encoded);
            }
            return DString();
        }

        // Raylib can report a trailing NUL in output size; exclude it from BASIC string payload.
        if (encoded[outputSize - 1] == '\0') {
            outputSize--;
        }

        DString result(encoded, outputSize);
        MemFree(encoded);
        return result;
    }

    DString func__base64decode(std::string_view input) {
        int32_t outputSize = 0;
        const std::string inputText(input);
        unsigned char *decoded = DecodeDataBase64(inputText.c_str(), &outputSize);
        if (!decoded || outputSize <= 0) {
            if (decoded) {
                MemFree(decoded);
            }
            return {};
        }

        DString result(reinterpret_cast<const char *>(decoded), outputSize);
        MemFree(decoded);
        return result;
    }

    DString func__deflate(std::string_view input, int32_t level, int32_t hasLevelArg) {
        (void)level;
        (void)hasLevelArg;

        SetTraceLogLevel(LOG_ERROR);
        int32_t raylibSize = 0;
        unsigned char *raylibCompressed = CompressData(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &raylibSize);
        SetTraceLogLevel(LOG_INFO);

        if (!raylibCompressed || raylibSize <= 0) {
            if (raylibCompressed) {
                MemFree(raylibCompressed);
            }
            return {};
        }

        DString result(reinterpret_cast<const char *>(raylibCompressed), raylibSize);
        MemFree(raylibCompressed);
        return result;
    }

    DString func__inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg) {
        (void)originalSize;
        (void)hasOriginalSizeArg;

        SetTraceLogLevel(LOG_ERROR);
        int32_t raylibSize = 0;
        unsigned char *raylibDecompressed = DecompressData(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &raylibSize);
        SetTraceLogLevel(LOG_INFO);

        if (!raylibDecompressed || raylibSize <= 0) {
            if (raylibDecompressed) {
                MemFree(raylibDecompressed);
            }
            return {};
        }

        DString result(reinterpret_cast<const char *>(raylibDecompressed), raylibSize);
        MemFree(raylibDecompressed);
        return result;
    }

} // namespace QBC
