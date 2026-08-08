#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>

namespace QBX {
    namespace Codec {

        DString Base64Encode(std::string_view input) {
            int32_t outputSize = 0;
            char *encoded = EncodeDataBase64(reinterpret_cast<const unsigned char *>(input.data()), static_cast<int>(input.size()), &outputSize);
            if (!encoded || outputSize <= 0) {
                if (encoded) {
                    MemFree(encoded);
                }
                return DString();
            }

            if (encoded[outputSize - 1] == '\0') {
                outputSize--;
            }

            DString result(encoded, outputSize);
            MemFree(encoded);
            return result;
        }

    } // namespace Codec
} // namespace QBX
