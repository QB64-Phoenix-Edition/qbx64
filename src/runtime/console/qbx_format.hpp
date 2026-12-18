#pragma once

#include "string/qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBX {
    namespace Format {

        int32_t PrintUsing(std::string_view format, int32_t pos, DString &text, std::string_view value);
        int32_t PrintUsingSingle(std::string_view format, float value, int32_t pos, DString &text);
        int32_t PrintUsingDouble(std::string_view format, double value, int32_t pos, DString &text);
        int32_t PrintUsingFloat(std::string_view format, long double value, int32_t pos, DString &text);
        int32_t PrintUsingInteger64(std::string_view format, int64_t value, int32_t pos, DString &text);
        int32_t PrintUsingUnsigned64(std::string_view format, uint64_t value, int32_t pos, DString &text);

    } // namespace Format
} // namespace QBX
