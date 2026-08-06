#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBC {
    namespace Codec {

        DString Base64Encode(std::string_view input);
        DString Base64Decode(std::string_view input);
        DString Deflate(std::string_view input, int32_t level, int32_t hasLevelArg);
        DString Inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg);

    } // namespace Codec
} // namespace QBC
