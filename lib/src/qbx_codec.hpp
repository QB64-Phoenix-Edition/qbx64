#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBC {

    DString func__base64encode(std::string_view input);
    DString func__base64decode(std::string_view input);
    DString func__deflate(std::string_view input, int32_t level, int32_t hasLevelArg);
    DString func__inflate(std::string_view input, int32_t originalSize, int32_t hasOriginalSizeArg);

} // namespace QBC
