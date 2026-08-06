#include "qbx_filesystem.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>

namespace QBC {
    namespace FileSystem {

        void Open(std::string_view path, int32_t mode, int32_t access, int32_t lock, int32_t fileNum, int32_t reclen, int32_t isBinary) {
            (void)path;
            (void)mode;
            (void)access;
            (void)lock;
            (void)fileNum;
            (void)reclen;
            (void)isBinary;
        }

    } // namespace FileSystem
} // namespace QBC
