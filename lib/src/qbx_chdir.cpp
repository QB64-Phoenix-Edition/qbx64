#include "qbx_filesystem.hpp"

#include <filesystem>

namespace QBC {
    namespace FileSystem {

        void ChangeDirectory(std::string_view path) {
            std::error_code ec;
            std::filesystem::current_path(std::filesystem::path(path), ec);
        }

    } // namespace FileSystem
} // namespace QBC
