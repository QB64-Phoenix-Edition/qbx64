#pragma once

#include "qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBC {
    namespace FileSystem {

        void ChangeDirectory(std::string_view path);
        void Delete(std::string_view path);
        void Open(std::string_view path, int32_t mode, int32_t access, int32_t lock, int64_t fileNum, int64_t reclen, int32_t isBinary);
        void Close(int64_t fileNum, int32_t all);
        int64_t FreeFile();
        void Put(int64_t fileNum, int64_t pos, std::string_view data, int32_t hasPos);

    } // namespace FileSystem
} // namespace QBC
