#pragma once

#include "qbx_string.hpp"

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

    } // namespace Codec
} // namespace QBX
