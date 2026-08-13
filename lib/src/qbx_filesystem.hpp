#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBX {
    namespace FileSystem {

        void Delete(std::string_view path);
        int64_t FreeFile();
        DString ReadFile(std::string_view path);

    } // namespace FileSystem
} // namespace QBX
