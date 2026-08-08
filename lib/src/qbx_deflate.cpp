#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>

namespace QBX {
    namespace Codec {

        DString Deflate(std::string_view input, int32_t level, int32_t hasLevelArg) {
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

    } // namespace Codec
} // namespace QBX
