#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBC {
    namespace FileSystem {

        void Delete(std::string_view path);
        int64_t FreeFile();

    } // namespace FileSystem
} // namespace QBC
