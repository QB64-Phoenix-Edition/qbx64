#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>

namespace QBX {
    namespace Codec {

        DString Inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg) {
            (void)originalSize;
            (void)hasOriginalSizeArg;

            SetTraceLogLevel(LOG_ERROR);
            int32_t raylibSize = 0;
            unsigned char *raylibDecompressed =
                DecompressData(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &raylibSize);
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

    } // namespace Codec
} // namespace QBX
