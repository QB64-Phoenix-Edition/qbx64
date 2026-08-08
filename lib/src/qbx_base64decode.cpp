#include "qbx_codec.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <string>

namespace QBX {
    namespace Codec {

        DString Base64Decode(std::string_view input) {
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

    } // namespace Codec
} // namespace QBX
